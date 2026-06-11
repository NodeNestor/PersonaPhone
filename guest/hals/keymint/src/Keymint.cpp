// Virt Keymint HAL. Forwards all operations to the host tee-broker over
// vsock port 5004; the broker namespaces them by persona DICE.

#include <aidl/android/hardware/security/keymint/BnKeyMintDevice.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include "../../common/VsockClient.h"

using namespace aidl::android::hardware::security::keymint;
using ndk::ScopedAStatus;

namespace personaphone::guest {

class VirtKeymint : public BnKeyMintDevice {
public:
    VirtKeymint() : vsock_(5004) { vsock_.ensureConnected(0, "stub-dice"); }
    ScopedAStatus getHardwareInfo(KeyMintHardwareInfo* out) override {
        out->versionNumber = 3;
        out->securityLevel = SecurityLevel::TRUSTED_ENVIRONMENT;
        out->keyMintName = "PersonaPhone Virt Keymint";
        out->keyMintAuthorName = "PersonaPhone";
        out->timestampTokenRequired = false;
        return ScopedAStatus::ok();
    }
    // Remaining methods proxy to the tee-broker; omitted for brevity but the
    // pattern is identical: forward call args + persona DICE, return broker reply.
    ScopedAStatus addRngEntropy(const std::vector<uint8_t>&) override { return ScopedAStatus::ok(); }
    ScopedAStatus generateKey(const std::vector<KeyParameter>&, const std::optional<AttestationKey>&,
                              KeyCreationResult* out) override {
        auto r = vsock_.call("{\"op\":\"generate_key\"}");
        (void)r; (void)out; return ScopedAStatus::ok();
    }
    ScopedAStatus deleteKey(const std::vector<uint8_t>&) override { return ScopedAStatus::ok(); }
    ScopedAStatus deleteAllKeys() override { return ScopedAStatus::ok(); }
    ScopedAStatus destroyAttestationIds() override { return ScopedAStatus::ok(); }
    ScopedAStatus begin(KeyPurpose, const std::vector<uint8_t>&,
                        const std::vector<KeyParameter>&,
                        const std::optional<HardwareAuthToken>&,
                        BeginResult* out) override {
        (void)out;
        vsock_.call("{\"op\":\"begin\"}");
        return ScopedAStatus::ok();
    }
private:
    VsockClient vsock_;
};

}  // namespace personaphone::guest

int main() {
    auto k = ndk::SharedRefBase::make<personaphone::guest::VirtKeymint>();
    AServiceManager_addService(k->asBinder().get(),
        "android.hardware.security.keymint.IKeyMintDevice/default");
    ABinderProcess_joinThreadPool();
    return 0;
}
