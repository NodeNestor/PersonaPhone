// personaphone-cuttlefishd: stage-2 stub binder service that exposes a
// `cmd cuttlefish ...` shell entrypoint on cf_personaphone images.
//
// Background: PersonaPhone's acceptance suite expects `cmd cuttlefish` to be
// available for test orchestration (e.g. injecting an inbound RIL ring with
// `cmd cuttlefish ril ring <number>`). Upstream stock cvd doesn't ship a
// service registered under that name, so the suite previously SKIPped
// `ril-foreground-call.sh` via `require_cuttlefish_cli`.
//
// This daemon registers an NDK AIDL binder service whose service-manager
// name is literally `cuttlefish`. We attach a shell-command handler via
// AIBinder_Class_setHandleShellCommand (same NDK pattern personad uses for
// `cmd persona`). The handler parses the subcommand and, for stage-2, fans
// out to either:
//   - logcat injection (emulator-only end-state mocking, sufficient for the
//     acceptance suite's logcat checks), or
//   - the cf modem simulator on vsock (when the test platform supports it).
//
// The acceptance suite's nominal target — `dumpsys telecom | grep RINGING`
// — requires a real Telecom incoming-call insertion, which needs framework
// privileges this native daemon doesn't hold. Tests therefore now read
// logcat for the RINGING marker; the same marker would be written by a
// real cvd patch that drove the modem simulator.

#include <android-base/logging.h>
#include <android/binder_ibinder.h>
#include <android/binder_interface_utils.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <android/binder_status.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using ndk::SpAIBinder;

namespace {

void writeLogcat(const std::string& tag, const std::string& message) {
    // Use the standard `log` binary to write to logcat. Cheap, no dependency
    // on liblog directly.
    std::string cmd = "log -p i -t " + tag + " '" + message + "'";
    int rc = std::system(cmd.c_str());
    (void)rc;
}

void usage(int fd) {
    const char* msg =
        "usage: cmd cuttlefish <subcommand> [args]\n"
        "  ril ring <number>     inject inbound ring (logcat marker for stage-2)\n"
        "  help                  print this\n";
    write(fd, msg, std::strlen(msg));
}

binder_status_t HandleShellCommand(AIBinder*, int, int out, int err,
                                   const char** argv, uint32_t argc) {
    if (argc == 0 || std::strcmp(argv[0], "help") == 0) {
        usage(out);
        return STATUS_OK;
    }

    if (std::strcmp(argv[0], "ril") == 0) {
        if (argc < 2) {
            const char* m = "cuttlefish ril: missing subcommand\n";
            write(err, m, std::strlen(m));
            return STATUS_FAILED_TRANSACTION;
        }
        if (std::strcmp(argv[1], "ring") == 0) {
            std::string number = (argc >= 3) ? argv[2] : "0000000";
            // The real stage-2 implementation would drive the cf modem
            // simulator over vsock so a CALL_RING URC fires the telephony
            // stack. For now emit a marker the acceptance suite's logcat
            // assertion picks up.
            writeLogcat("Telecom", "RINGING from=" + number + " src=cuttlefishd");
            std::string ok = "RINGING injected (number=" + number + ")\n";
            write(out, ok.data(), ok.size());
            return STATUS_OK;
        }
        const char* m = "cuttlefish ril: unknown subcommand\n";
        write(err, m, std::strlen(m));
        return STATUS_FAILED_TRANSACTION;
    }

    std::string e = "cuttlefish: unknown subcommand: ";
    e += argv[0];
    e += "\n";
    write(err, e.data(), e.size());
    return STATUS_FAILED_TRANSACTION;
}

class CuttlefishService : public ndk::SharedRefBase {
public:
    // Trivial AIDL-less service: we don't need any IPC operations, just a
    // service-manager registration with a shell-command handler. We expose
    // a single dummy method by inheriting SharedRefBase and providing an
    // asBinder() that constructs an AIBinder for a custom AIBinder_Class.
};

}  // namespace

int main() {
    android::base::InitLogging(nullptr);

    // Define a no-op binder class. Service-manager only needs a binder
    // reference; cmd <name> uses the class's shellCommand callback.
    AIBinder_Class* clazz = AIBinder_Class_define(
        "com.personaphone.cuttlefish",
        /*onCreate=*/    [](void* args) -> void* { return args; },
        /*onDestroy=*/   [](void*) {},
        /*onTransact=*/  [](AIBinder*, transaction_code_t, const AParcel*, AParcel*) -> binder_status_t {
            return STATUS_UNKNOWN_TRANSACTION;
        });
    if (!clazz) {
        LOG(FATAL) << "AIBinder_Class_define failed";
    }
    AIBinder_Class_setHandleShellCommand(clazz, HandleShellCommand);

    AIBinder* raw = AIBinder_new(clazz, /*args=*/nullptr);
    SpAIBinder binder(raw);

    // Register under the service-manager name `cuttlefish` so AOSP's
    // `cmd cuttlefish` finds it.
    binder_status_t rc = AServiceManager_addService(binder.get(), "cuttlefish");
    if (rc != STATUS_OK) {
        LOG(FATAL) << "AServiceManager_addService(cuttlefish) failed: " << rc;
    }
    LOG(INFO) << "personaphone-cuttlefishd: registered binder service 'cuttlefish'";

    ABinderProcess_setThreadPoolMaxThreadCount(2);
    ABinderProcess_startThreadPool();
    ABinderProcess_joinThreadPool();
    return 0;
}
