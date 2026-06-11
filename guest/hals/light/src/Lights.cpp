// Virt Light HAL. Foreground only — background personas calling setLightState
// silently no-op.
#include <aidl/android/hardware/light/BnLights.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include "../../common/VsockClient.h"
using namespace aidl::android::hardware::light;
using ndk::ScopedAStatus;
namespace personaphone::guest {
class VirtLights : public BnLights {
public:
    VirtLights() : v_(5007) {}
    ScopedAStatus setLightState(int32_t id, const HwLightState& s) override {
        v_.ensureConnected(0, "stub");
        v_.call("{\"op\":\"set\",\"id\":" + std::to_string(id) +
                ",\"color\":" + std::to_string(s.color) + "}");
        return ScopedAStatus::ok();
    }
    ScopedAStatus getLights(std::vector<HwLight>* out) override { out->clear(); return ScopedAStatus::ok(); }
private: VsockClient v_;
};
}
int main() {
    auto s = ndk::SharedRefBase::make<personaphone::guest::VirtLights>();
    AServiceManager_addService(s->asBinder().get(),
        "android.hardware.light.ILights/default");
    ABinderProcess_joinThreadPool();
    return 0;
}
