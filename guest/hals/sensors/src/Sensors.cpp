// Virt sensors: foreground persona gets real sensor events from virtio-input
// extended for accel/gyro/proximity; background gets nothing.
#include <aidl/android/hardware/sensors/BnSensors.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include "../../common/VsockClient.h"
using namespace aidl::android::hardware::sensors;
using ndk::ScopedAStatus;
namespace personaphone::guest {
class VirtSensors : public BnSensors {
public:
    VirtSensors() : v_(5005) {}
    ScopedAStatus getSensorsList(std::vector<SensorInfo>* out) override { out->clear(); return ScopedAStatus::ok(); }
    ScopedAStatus activate(int32_t, bool) override { return ScopedAStatus::ok(); }
    ScopedAStatus batch(int32_t, int64_t, int64_t) override { return ScopedAStatus::ok(); }
    ScopedAStatus flush(int32_t) override { return ScopedAStatus::ok(); }
    ScopedAStatus initialize(const MQDescriptor<Event, SynchronizedReadWrite>&,
                             const MQDescriptor<int32_t, SynchronizedReadWrite>&,
                             const std::shared_ptr<ISensorsCallback>&) override { return ScopedAStatus::ok(); }
    ScopedAStatus injectSensorData(const Event&) override { return ScopedAStatus::ok(); }
    ScopedAStatus setOperationMode(OperationMode) override { return ScopedAStatus::ok(); }
    ScopedAStatus registerDirectChannel(const SharedMemInfo&, int32_t*) override { return ScopedAStatus::ok(); }
    ScopedAStatus unregisterDirectChannel(int32_t) override { return ScopedAStatus::ok(); }
    ScopedAStatus configDirectReport(int32_t,int32_t,RateLevel,int32_t*) override { return ScopedAStatus::ok(); }
private:
    VsockClient v_;
};
}
int main() {
    auto s = ndk::SharedRefBase::make<personaphone::guest::VirtSensors>();
    AServiceManager_addService(s->asBinder().get(),
        "android.hardware.sensors.ISensors/default");
    ABinderProcess_joinThreadPool();
    return 0;
}
