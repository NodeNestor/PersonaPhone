// Virt vibrator HAL. Foreground-only.
#include <aidl/android/hardware/vibrator/BnVibrator.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include "../../common/VsockClient.h"
using namespace aidl::android::hardware::vibrator;
using ndk::ScopedAStatus;
namespace personaphone::guest {
class VirtVibrator : public BnVibrator {
public:
    VirtVibrator() : v_(5008) {}
    ScopedAStatus getCapabilities(int32_t* out) override { *out = 0; return ScopedAStatus::ok(); }
    ScopedAStatus off() override { v_.call("{\"op\":\"off\"}"); return ScopedAStatus::ok(); }
    ScopedAStatus on(int32_t timeoutMs, const std::shared_ptr<IVibratorCallback>&) override {
        v_.ensureConnected(0, "stub");
        v_.call("{\"op\":\"on\",\"ms\":" + std::to_string(timeoutMs) + "}");
        return ScopedAStatus::ok();
    }
    ScopedAStatus perform(Effect, EffectStrength, const std::shared_ptr<IVibratorCallback>&, int32_t*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getSupportedEffects(std::vector<Effect>* out) override { out->clear(); return ScopedAStatus::ok(); }
    ScopedAStatus setAmplitude(float) override { return ScopedAStatus::ok(); }
    ScopedAStatus setExternalControl(bool) override { return ScopedAStatus::ok(); }
    ScopedAStatus getCompositionDelayMax(int32_t*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getCompositionSizeMax(int32_t*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getSupportedPrimitives(std::vector<CompositePrimitive>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getPrimitiveDuration(CompositePrimitive, int32_t*) override { return ScopedAStatus::ok(); }
    ScopedAStatus compose(const std::vector<CompositeEffect>&, const std::shared_ptr<IVibratorCallback>&) override { return ScopedAStatus::ok(); }
    ScopedAStatus getSupportedAlwaysOnEffects(std::vector<Effect>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus alwaysOnEnable(int32_t, Effect, EffectStrength) override { return ScopedAStatus::ok(); }
    ScopedAStatus alwaysOnDisable(int32_t) override { return ScopedAStatus::ok(); }
    ScopedAStatus getResonantFrequency(float*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getQFactor(float*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getFrequencyResolution(float*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getFrequencyMinimum(float*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getBandwidthAmplitudeMap(std::vector<float>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getPwlePrimitiveDurationMax(int32_t*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getPwleCompositionSizeMax(int32_t*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getSupportedBraking(std::vector<Braking>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus composePwle(const std::vector<PrimitivePwle>&, const std::shared_ptr<IVibratorCallback>&) override { return ScopedAStatus::ok(); }
private: VsockClient v_;
};
}
int main() {
    auto s = ndk::SharedRefBase::make<personaphone::guest::VirtVibrator>();
    AServiceManager_addService(s->asBinder().get(),
        "android.hardware.vibrator.IVibrator/default");
    ABinderProcess_joinThreadPool();
    return 0;
}
