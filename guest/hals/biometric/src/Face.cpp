// Virt face HAL. Same as fingerprint, but uses face IDs and a different vsock
// sub-protocol ("face_enroll", "face_auth"). Falls back to NOT_SUPPORTED if
// the host has no face camera (Pixel currently has no face HAL — Cuttlefish
// uses the webcam).

#include <aidl/android/hardware/biometrics/face/BnFace.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include "../../common/VsockClient.h"

using namespace aidl::android::hardware::biometrics::face;
using ndk::ScopedAStatus;

namespace personaphone::guest {

class VirtFace : public BnFace {
public:
    VirtFace() : vsock_(5003) {}
    ScopedAStatus getSensorProps(std::vector<SensorProps>* out) override {
        out->clear(); return ScopedAStatus::ok();
    }
    ScopedAStatus createSession(int32_t, int32_t userId,
                                const std::shared_ptr<ISessionCallback>& cb,
                                std::shared_ptr<ISession>*) override {
        cb->onError(Error::HW_UNAVAILABLE, 0);
        return ScopedAStatus::ok();
    }
private:
    VsockClient vsock_;
};

}  // namespace personaphone::guest

int main() {
    auto s = ndk::SharedRefBase::make<personaphone::guest::VirtFace>();
    AServiceManager_addService(s->asBinder().get(),
        "android.hardware.biometrics.face.IFace/default");
    ABinderProcess_joinThreadPool();
    return 0;
}
