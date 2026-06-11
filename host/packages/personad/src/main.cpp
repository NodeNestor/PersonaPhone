#include "PersonaService.h"
#include <aidl/com/personaphone/PersonaConfig.h>
#include <aidl/com/personaphone/PersonaStatus.h>
#include <android-base/logging.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include <unistd.h>

using aidl::com::personaphone::PersonaConfig;
using aidl::com::personaphone::PersonaStatus;

namespace {

// Pointer to the running service so the shell-command handler (a C callback)
// can dispatch to it. Set in main() before AServiceManager_addService.
std::shared_ptr<personaphone::PersonaService>* g_service = nullptr;

void printf_to(int fd, const char* fmt, ...) {
    char buf[512];
    va_list ap; va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (n > 0) write(fd, buf, n);
}

binder_status_t HandlePersonaShellCommand(
        AIBinder* /*binder*/, int /*in*/, int out, int err,
        const char** argv, uint32_t argc) {
    if (!g_service || !*g_service) {
        printf_to(err, "personad: service not available\n");
        return STATUS_FAILED_TRANSACTION;
    }
    auto& svc = **g_service;

    auto help = [&]() {
        printf_to(out,
            "usage: cmd persona <subcommand> [args]\n"
            "  create  --name=N --image=I [--mem=BYTES] [--vcpus=N]\n"
            "  start   <id>\n"
            "  suspend <id>\n"
            "  resume  <id>\n"
            "  destroy <id>\n"
            "  switch  <id> [--no-isolate]\n"
            "  status  <id>\n"
            "  list\n"
            "  isolate on|off|status\n"
            "  help\n");
    };

    if (argc == 0 || std::strcmp(argv[0], "help") == 0) {
        help();
        return STATUS_OK;
    }

    if (std::strcmp(argv[0], "create") == 0) {
        PersonaConfig cfg;
        cfg.name = "unnamed";
        cfg.image = "stock-pixel";
        cfg.memBytes = 2L * 1024 * 1024 * 1024;
        cfg.vcpus = 2;
        cfg.egressJson = "{}";
        cfg.encryptedSnapshot = false;
        cfg.autoSuspendIdleMs = 0;
        cfg.launcherSlot = -1;
        for (uint32_t i = 1; i < argc; ++i) {
            std::string a = argv[i];
            if (a.rfind("--name=", 0) == 0)        cfg.name = a.substr(7);
            else if (a.rfind("--image=", 0) == 0)  cfg.image = a.substr(8);
            else if (a.rfind("--mem=", 0) == 0) {
                std::string v = a.substr(6);
                long mult = 1;
                if (!v.empty() && (v.back() == 'G' || v.back() == 'g')) { mult = 1L<<30; v.pop_back(); }
                else if (!v.empty() && (v.back() == 'M' || v.back() == 'm')) { mult = 1L<<20; v.pop_back(); }
                cfg.memBytes = std::strtol(v.c_str(), nullptr, 10) * mult;
            }
            else if (a.rfind("--vcpus=", 0) == 0)
                cfg.vcpus = static_cast<int32_t>(std::strtol(a.substr(8).c_str(), nullptr, 10));
        }
        int32_t id = -1;
        auto s = svc.createPersona(cfg, &id);
        if (!s.isOk()) {
            printf_to(err, "create failed: %s\n", s.getMessage());
            return STATUS_FAILED_TRANSACTION;
        }
        printf_to(out, "%d\n", id);
        return STATUS_OK;
    }

    auto need_id = [&](int32_t* out_id) -> bool {
        if (argc < 2) { printf_to(err, "missing <id>\n"); return false; }
        // AOSP builds with -fno-exceptions, so std::stoi is off-limits.
        char* endp = nullptr;
        long v = std::strtol(argv[1], &endp, 10);
        if (endp == argv[1] || (endp && *endp != '\0')) {
            printf_to(err, "bad id '%s'\n", argv[1]); return false;
        }
        *out_id = static_cast<int32_t>(v);
        return true;
    };

    int32_t id;
    if (std::strcmp(argv[0], "start") == 0) {
        if (!need_id(&id)) return STATUS_FAILED_TRANSACTION;
        svc.startPersona(id);
        printf_to(out, "OK\n");
        return STATUS_OK;
    }
    if (std::strcmp(argv[0], "suspend") == 0) {
        if (!need_id(&id)) return STATUS_FAILED_TRANSACTION;
        svc.suspendPersona(id);
        printf_to(out, "OK\n");
        return STATUS_OK;
    }
    if (std::strcmp(argv[0], "resume") == 0) {
        if (!need_id(&id)) return STATUS_FAILED_TRANSACTION;
        svc.resumePersona(id);
        printf_to(out, "OK\n");
        return STATUS_OK;
    }
    if (std::strcmp(argv[0], "destroy") == 0) {
        if (!need_id(&id)) return STATUS_FAILED_TRANSACTION;
        svc.destroyPersona(id);
        printf_to(out, "OK\n");
        return STATUS_OK;
    }
    if (std::strcmp(argv[0], "switch") == 0) {
        if (!need_id(&id)) return STATUS_FAILED_TRANSACTION;
        bool isolate = (id != 0);  // default: lock host when leaving it
        for (uint32_t i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--no-isolate") == 0) isolate = false;
        }
        svc.setIsolateOnNextSwitch(isolate);
        svc.switchToPersona(id);
        printf_to(out, "OK\n");
        return STATUS_OK;
    }
    if (std::strcmp(argv[0], "isolate") == 0) {
        const char* mode = (argc >= 2) ? argv[1] : "status";
        if (std::strcmp(mode, "on") != 0 && std::strcmp(mode, "off") != 0 &&
            std::strcmp(mode, "status") != 0) {
            printf_to(err, "isolate: expected on|off|status\n");
            return STATUS_FAILED_TRANSACTION;
        }
        std::string cmd = "/system/etc/personaphone/host-isolate.sh ";
        cmd += mode;
        int rc = std::system(cmd.c_str());
        printf_to(out, "rc=%d\n", rc);
        return STATUS_OK;
    }
    if (std::strcmp(argv[0], "status") == 0) {
        if (!need_id(&id)) return STATUS_FAILED_TRANSACTION;
        PersonaStatus st;
        auto s = svc.getStatus(id, &st);
        if (!s.isOk()) {
            printf_to(out, "no such persona %d\n", id);
            return STATUS_OK;
        }
        printf_to(out, "id=%d name=%s state=%s fg=%s\n",
                  st.personaId, st.name.c_str(), st.state.c_str(),
                  st.isForeground ? "true" : "false");
        return STATUS_OK;
    }
    if (std::strcmp(argv[0], "list") == 0) {
        std::vector<int32_t> ids;
        svc.listPersonas(&ids);
        for (auto id : ids) printf_to(out, "%d\n", id);
        return STATUS_OK;
    }

    printf_to(err, "unknown subcommand '%s' (try 'help')\n", argv[0]);
    return STATUS_FAILED_TRANSACTION;
}

}  // namespace

int main() {
    using namespace personaphone;
    android::base::InitLogging(nullptr);
    LOG(INFO) << "personad starting";

    auto service = ndk::SharedRefBase::make<PersonaService>();
    g_service = &service;

    // Hold the SpAIBinder in a named variable so the underlying AIBinder
    // outlives all the addService calls. A raw pointer from a temporary
    // SpAIBinder.get() leads to a SEGV at main+~424 (decStrong runs at the
    // end of the full-expression).
    ndk::SpAIBinder binder = service->asBinder();

    // Install shell command handler so `cmd persona <args>` dispatches into
    // PersonaService methods. AIBinder_getClass returns const; the setter
    // mutates it, so const_cast is required.
    AIBinder_Class* clazz = const_cast<AIBinder_Class*>(AIBinder_getClass(binder.get()));
    if (clazz != nullptr) {
        AIBinder_Class_setHandleShellCommand(clazz, HandlePersonaShellCommand);
    }

    const std::string fullName = "com.personaphone.IPersonaService/default";
    auto status = AServiceManager_addService(binder.get(), fullName.c_str());
    if (status != STATUS_OK) {
        LOG(FATAL) << "Failed to publish " << fullName;
    }

    const std::string shortName = "persona";
    status = AServiceManager_addService(binder.get(), shortName.c_str());
    if (status != STATUS_OK) {
        LOG(WARNING) << "Failed to publish alias '" << shortName
                     << "'; status=" << status;
    }

    ABinderProcess_setThreadPoolMaxThreadCount(8);
    ABinderProcess_startThreadPool();
    ABinderProcess_joinThreadPool();
    return 0;
}
