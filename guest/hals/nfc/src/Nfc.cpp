// Virt NFC HAL — implements android.hardware.nfc.INfc by forwarding every NCI
// packet over vsock to the host NFC arbitrator (port 5001). Background
// personas receive STATE_DISABLED.

#include <aidl/android/hardware/nfc/BnNfc.h>
#include <aidl/android/hardware/nfc/INfcClientCallback.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <android-base/logging.h>
#include "../../common/VsockClient.h"

using namespace aidl::android::hardware::nfc;
using ndk::ScopedAStatus;

namespace personaphone::guest {

static std::string hex(const std::vector<uint8_t>& v) {
    static const char* d = "0123456789abcdef";
    std::string s; s.reserve(v.size() * 2);
    for (uint8_t b : v) { s.push_back(d[b >> 4]); s.push_back(d[b & 0xF]); }
    return s;
}
static std::vector<uint8_t> unhex(const std::string& s) {
    std::vector<uint8_t> o;
    for (size_t i = 0; i + 1 < s.size(); i += 2)
        o.push_back(std::stoi(s.substr(i, 2), nullptr, 16));
    return o;
}

class VirtNfc : public BnNfc {
public:
    VirtNfc() : vsock_(5001) {}

    ScopedAStatus open(const std::shared_ptr<INfcClientCallback>& cb) override {
        cb_ = cb;
        if (!vsock_.ensureConnected(personaId(), diceChain()))
            return ScopedAStatus::fromServiceSpecificError(-1);
        return ScopedAStatus::ok();
    }

    ScopedAStatus close(NfcCloseType) override {
        cb_.reset(); return ScopedAStatus::ok();
    }

    ScopedAStatus write(const std::vector<uint8_t>& data, int32_t* out) override {
        auto resp = vsock_.call("{\"op\":\"nci\",\"packet\":\"" + hex(data) + "\"}");
        // If success, parse out packet and post via callback for the NCI reply.
        auto pos = resp.find("\"packet\":\"");
        if (pos != std::string::npos) {
            auto e = resp.find('"', pos + 10);
            auto reply = unhex(resp.substr(pos + 10, e - pos - 10));
            if (cb_) cb_->sendData(reply);
        }
        *out = data.size();
        return ScopedAStatus::ok();
    }

    ScopedAStatus coreInitialized() override { return ScopedAStatus::ok(); }
    ScopedAStatus prediscover()    override { return ScopedAStatus::ok(); }
    ScopedAStatus controlGranted() override { return ScopedAStatus::ok(); }
    ScopedAStatus powerCycle()     override { return ScopedAStatus::ok(); }
    ScopedAStatus factoryReset()   override { return ScopedAStatus::ok(); }
    ScopedAStatus getConfig(NfcConfig* out) override {
        *out = NfcConfig{};
        return ScopedAStatus::ok();
    }

private:
    int personaId() const {
        // Per pVM, the persona id is exposed via ro.boot.personaphone.persona_id.
        char buf[16] = {};
        FILE* f = fopen("/proc/sys/kernel/random/uuid", "r"); fclose(f);
        FILE* p = fopen("/dev/__properties__/ro.boot.personaphone.persona_id", "r");
        if (p) { fread(buf, 1, sizeof(buf) - 1, p); fclose(p); }
        return atoi(buf);
    }
    std::string diceChain() const {
        // pvmfw writes the DICE chain to /proc/device-tree/avf/dice-chain.
        FILE* f = fopen("/proc/device-tree/avf/dice-chain", "rb");
        if (!f) return "stub-dice";
        std::string s; char c[1024]; size_t n;
        while ((n = fread(c, 1, sizeof(c), f)) > 0) s.append(c, n);
        fclose(f);
        return s.empty() ? std::string("stub-dice") : s;
    }

    VsockClient vsock_;
    std::shared_ptr<INfcClientCallback> cb_;
};

}  // namespace personaphone::guest

int main() {
    using personaphone::guest::VirtNfc;
    ABinderProcess_setThreadPoolMaxThreadCount(4);
    auto svc = ndk::SharedRefBase::make<VirtNfc>();
    AServiceManager_addService(svc->asBinder().get(),
        "android.hardware.nfc.INfc/default");
    ABinderProcess_joinThreadPool();
    return 0;
}
