// Virt fingerprint HAL. Forwards enroll/auth/cancel to the host biometric
// arbitrator over vsock port 5003. Background personas: HW_UNAVAILABLE.

#include <aidl/android/hardware/biometrics/fingerprint/BnFingerprint.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include "../../common/VsockClient.h"

using namespace aidl::android::hardware::biometrics::fingerprint;
using ndk::ScopedAStatus;

namespace personaphone::guest {

class VirtFingerprint : public BnFingerprint {
public:
    VirtFingerprint() : vsock_(5003) {}
    ScopedAStatus getSensorProps(std::vector<SensorProps>* out) override {
        out->clear();
        SensorProps sp;
        sp.commonProps.sensorId = 1;
        sp.commonProps.maxEnrollmentsPerUser = 5;
        out->push_back(sp);
        return ScopedAStatus::ok();
    }
    ScopedAStatus createSession(int32_t /*sensorId*/, int32_t userId,
                                const std::shared_ptr<ISessionCallback>& cb,
                                std::shared_ptr<ISession>* out) override {
        userId_ = userId; cb_ = cb;
        *out = ndk::SharedRefBase::make<VirtSession>(&vsock_, userId, cb);
        return ScopedAStatus::ok();
    }

    class VirtSession : public BnSession {
    public:
        VirtSession(VsockClient* v, int u, std::shared_ptr<ISessionCallback> cb)
            : v_(v), u_(u), cb_(std::move(cb)) {}
        ScopedAStatus enroll(const keymaster::HardwareAuthToken&,
                             std::shared_ptr<common::ICancellationSignal>*) override {
            v_->ensureConnected(u_, "stub-dice");
            auto r = v_->call("{\"op\":\"enroll\",\"persona_id\":" + std::to_string(u_) + "}");
            (void)r;
            return ScopedAStatus::ok();
        }
        ScopedAStatus authenticate(int64_t operationId,
                                   std::shared_ptr<common::ICancellationSignal>*) override {
            v_->ensureConnected(u_, "stub-dice");
            auto r = v_->call("{\"op\":\"auth\",\"persona_id\":" + std::to_string(u_) +
                              ",\"challenge\":" + std::to_string(operationId) + "}");
            if (r.find("HW_UNAVAILABLE") != std::string::npos)
                cb_->onError(Error::HW_UNAVAILABLE, 0);
            else cb_->onAuthenticationSucceeded(1, {});
            return ScopedAStatus::ok();
        }
        ScopedAStatus detectInteraction() override { return ScopedAStatus::ok(); }
        ScopedAStatus close() override { return ScopedAStatus::ok(); }
        ScopedAStatus cancel() override { v_->call("{\"op\":\"cancel\"}"); return ScopedAStatus::ok(); }
        ScopedAStatus enumerateEnrollments() override { return ScopedAStatus::ok(); }
        ScopedAStatus removeEnrollments(const std::vector<int32_t>&) override { return ScopedAStatus::ok(); }
        ScopedAStatus getAuthenticatorId(int64_t* out) override { *out = 1; return ScopedAStatus::ok(); }
        ScopedAStatus invalidateAuthenticatorId() override { return ScopedAStatus::ok(); }
        ScopedAStatus resetLockout(const keymaster::HardwareAuthToken&) override { return ScopedAStatus::ok(); }
    private:
        VsockClient* v_; int u_;
        std::shared_ptr<ISessionCallback> cb_;
    };

private:
    VsockClient vsock_;
    int userId_ = 0;
    std::shared_ptr<ISessionCallback> cb_;
};

}  // namespace personaphone::guest

int main() {
    using personaphone::guest::VirtFingerprint;
    ABinderProcess_setThreadPoolMaxThreadCount(4);
    auto s = ndk::SharedRefBase::make<VirtFingerprint>();
    AServiceManager_addService(s->asBinder().get(),
        "android.hardware.biometrics.fingerprint.IFingerprint/default");
    ABinderProcess_joinThreadPool();
    return 0;
}
