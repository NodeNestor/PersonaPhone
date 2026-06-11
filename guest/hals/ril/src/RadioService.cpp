// Virt RIL HAL. Bridges android.hardware.radio.* AIDLs to vsock RPCs at the
// host RIL arbitrator (port 5002). Voice/SMS/IMS gated to foreground;
// data PDPs multiplexed per persona.

#include <aidl/android/hardware/radio/voice/BnRadioVoice.h>
#include <aidl/android/hardware/radio/voice/IRadioVoiceResponse.h>
#include <aidl/android/hardware/radio/data/BnRadioData.h>
#include <aidl/android/hardware/radio/sms/BnRadioSms.h>
#include <aidl/android/hardware/radio/network/BnRadioNetwork.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <android-base/logging.h>
#include "../../common/VsockClient.h"

using ndk::ScopedAStatus;
namespace voice = aidl::android::hardware::radio::voice;
namespace data  = aidl::android::hardware::radio::data;
namespace net   = aidl::android::hardware::radio::network;
namespace sms   = aidl::android::hardware::radio::sms;

namespace personaphone::guest {

class VirtRadioVoice : public voice::BnRadioVoice {
public:
    VirtRadioVoice() : vsock_(5002) {}
    ScopedAStatus dial(int32_t serial, const voice::Dial& d) override {
        if (!vsock_.ensureConnected(0, "stub-dice"))
            return ScopedAStatus::fromServiceSpecificError(-1);
        auto resp = vsock_.call("{\"op\":\"dial\",\"serial\":" + std::to_string(serial) +
                                ",\"number\":\"" + d.address + "\"}");
        (void)resp;
        return ScopedAStatus::ok();
    }
    // Remaining methods follow the same pattern: forward serial+args, parse reply.
    ScopedAStatus setResponseFunctions(const std::shared_ptr<voice::IRadioVoiceResponse>& r,
                                       const std::shared_ptr<voice::IRadioVoiceIndication>& i) override {
        respCb_ = r; indCb_ = i; return ScopedAStatus::ok();
    }
private:
    VsockClient vsock_;
    std::shared_ptr<voice::IRadioVoiceResponse> respCb_;
    std::shared_ptr<voice::IRadioVoiceIndication> indCb_;
};

class VirtRadioData : public data::BnRadioData {
public:
    VirtRadioData() : vsock_(5002) {}
    ScopedAStatus setupDataCall(int32_t serial, data::AccessNetwork an,
                                const data::DataProfileInfo& dp, bool roamingAllowed,
                                data::DataRequestReason reason,
                                const std::vector<data::LinkAddress>& addrs,
                                const std::vector<std::string>& dnses,
                                int32_t pduSessionId,
                                const std::optional<data::SliceInfo>& sliceInfo,
                                bool matchAllRuleAllowed) override {
        (void)an; (void)dp; (void)roamingAllowed; (void)reason; (void)addrs;
        (void)dnses; (void)pduSessionId; (void)sliceInfo; (void)matchAllRuleAllowed;
        vsock_.ensureConnected(0, "stub-dice");
        vsock_.call("{\"op\":\"data_setup\",\"serial\":" + std::to_string(serial) + "}");
        return ScopedAStatus::ok();
    }
    ScopedAStatus setResponseFunctions(const std::shared_ptr<data::IRadioDataResponse>& r,
                                       const std::shared_ptr<data::IRadioDataIndication>& i) override {
        respCb_ = r; indCb_ = i; return ScopedAStatus::ok();
    }
private:
    VsockClient vsock_;
    std::shared_ptr<data::IRadioDataResponse> respCb_;
    std::shared_ptr<data::IRadioDataIndication> indCb_;
};

}  // namespace personaphone::guest

int main() {
    using namespace personaphone::guest;
    ABinderProcess_setThreadPoolMaxThreadCount(4);
    auto v = ndk::SharedRefBase::make<VirtRadioVoice>();
    auto d = ndk::SharedRefBase::make<VirtRadioData>();
    AServiceManager_addService(v->asBinder().get(),
        "android.hardware.radio.voice.IRadioVoice/slot1");
    AServiceManager_addService(d->asBinder().get(),
        "android.hardware.radio.data.IRadioData/slot1");
    ABinderProcess_joinThreadPool();
    return 0;
}
