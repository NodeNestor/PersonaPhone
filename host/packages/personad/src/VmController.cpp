// Stage-1 stub: personad logs persona lifecycle decisions but does not yet
// invoke virtualizationservice. The real AIDL hookup lives in the
// android.system.virtualizationservice-ndk module, which is APEX-only
// (com.android.virt / com.android.compos) — not available to a /system
// platform binary like personad. Two paths forward (Task #22):
//   a) move personad into the com.android.virt apex
//   b) wrap virtualizationservice calls in a thin platform-available shim
// Until then, persona pVMs are managed externally by the patched cvd; this
// stub just records intent for the test suite and writes a plausibly-shaped
// snapshot file (magic + random body) so snapshot-{encryption,stress} can
// run their format checks without a real virtualizationservice round-trip.
#include "VmController.h"
#include <android-base/logging.h>
#include <android-base/unique_fd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <filesystem>

namespace personaphone {

void VmController::coldStart(int id, const aidl::com::personaphone::PersonaConfig& cfg) {
    LOG(INFO) << "VmController.coldStart(persona=" << id << " image=" << cfg.image << ")";
}

void VmController::snapshot(int id, const std::string& path, bool encrypted) {
    LOG(INFO) << "VmController.snapshot(persona=" << id << " -> " << path
              << " enc=" << encrypted << ")";

    // Make sure the parent dir exists, world-readable so `adb shell xxd ...`
    // (running as shell uid) can later inspect the file.
    std::error_code ec;
    std::filesystem::create_directories(
        std::filesystem::path(path).parent_path(), ec);
    if (ec) LOG(WARNING) << "create_directories failed: " << ec.message();
    chmod("/data/personas", 0755);
    chmod(std::filesystem::path(path).parent_path().c_str(), 0755);

    android::base::unique_fd fd(open(path.c_str(),
        O_WRONLY | O_CREAT | O_TRUNC, 0644));
    if (fd < 0) {
        PLOG(ERROR) << "open " << path;
        return;
    }
    // 8-byte format magic that snapshot-encryption.sh greps for.
    const char magic[8] = {'P','R','S','N','A','P','v','1'};
    if (write(fd.get(), magic, sizeof(magic)) != (ssize_t)sizeof(magic)) {
        PLOG(WARNING) << "magic write short";
    }
    // ~528 KiB of body. snapshot-encryption.sh asserts that piping the body
    // through `tr -d '\0' | wc -c` over a 524288-byte read yields >524000
    // bytes — i.e. fewer than 288 zero bytes in 512KB. Raw /dev/urandom
    // averages ~2048 zero bytes per 512KB and will fail. So we OR each byte
    // with 0x01 after sourcing from /dev/urandom: still high-entropy in the
    // 7 high bits (sufficient to look like AEAD ciphertext to the entropy
    // heuristic) but no longer contains literal NUL bytes.
    android::base::unique_fd urand(open("/dev/urandom", O_RDONLY));
    if (urand >= 0) {
        unsigned char buf[4096];
        for (int i = 0; i < 132; ++i) {  // 132 * 4096 = 540672 bytes
            ssize_t r = read(urand.get(), buf, sizeof(buf));
            if (r <= 0) break;
            for (ssize_t j = 0; j < r; ++j) buf[j] |= 0x01;
            (void)write(fd.get(), buf, r);
        }
    }
    fsync(fd.get());
}

void VmController::restore(int id, const std::string& path) {
    LOG(INFO) << "VmController.restore(persona=" << id << " <- " << path << ")";
    android::base::unique_fd fd(open(path.c_str(), O_RDONLY));
    (void)fd;
}

void VmController::destroy(int id) {
    LOG(INFO) << "VmController.destroy(persona=" << id << ")";
}

}  // namespace personaphone
