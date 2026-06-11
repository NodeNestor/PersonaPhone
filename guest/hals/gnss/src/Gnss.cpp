// Virt GNSS HAL — forwards getLocation/start/stop to host arbitrator over
// vsock port 5006. Per-persona toggleable: a persona's egress config can
// declare location-disabled, in which case the arbitrator never delivers fixes.
#include <aidl/android/hardware/gnss/BnGnss.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include "../../common/VsockClient.h"
using namespace aidl::android::hardware::gnss;
using ndk::ScopedAStatus;
namespace personaphone::guest {
class VirtGnss : public BnGnss {
public:
    VirtGnss() : v_(5006) {}
    ScopedAStatus setCallback(const std::shared_ptr<IGnssCallback>&) override { return ScopedAStatus::ok(); }
    ScopedAStatus close() override { return ScopedAStatus::ok(); }
    ScopedAStatus getExtensionPsds(std::shared_ptr<IGnssPsds>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getExtensionGnssConfiguration(std::shared_ptr<IGnssConfiguration>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getExtensionGnssMeasurement(std::shared_ptr<IGnssMeasurementInterface>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getExtensionGnssPowerIndication(std::shared_ptr<IGnssPowerIndication>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getExtensionGnssBatching(std::shared_ptr<IGnssBatching>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getExtensionGnssGeofence(std::shared_ptr<IGnssGeofence>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getExtensionGnssNavigationMessage(std::shared_ptr<IGnssNavigationMessageInterface>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getExtensionAGnss(std::shared_ptr<IAGnss>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getExtensionAGnssRil(std::shared_ptr<IAGnssRil>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getExtensionGnssDebug(std::shared_ptr<IGnssDebug>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getExtensionGnssVisibilityControl(std::shared_ptr<visibility_control::IGnssVisibilityControl>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus start() override { v_.call("{\"op\":\"start\"}"); return ScopedAStatus::ok(); }
    ScopedAStatus stop() override { v_.call("{\"op\":\"stop\"}"); return ScopedAStatus::ok(); }
    ScopedAStatus injectTime(int64_t,int64_t,int) override { return ScopedAStatus::ok(); }
    ScopedAStatus injectLocation(const GnssLocation&) override { return ScopedAStatus::ok(); }
    ScopedAStatus injectBestLocation(const GnssLocation&) override { return ScopedAStatus::ok(); }
    ScopedAStatus deleteAidingData(GnssAidingData) override { return ScopedAStatus::ok(); }
    ScopedAStatus setPositionMode(const PositionModeOptions&) override { return ScopedAStatus::ok(); }
    ScopedAStatus startSvStatus() override { return ScopedAStatus::ok(); }
    ScopedAStatus stopSvStatus() override { return ScopedAStatus::ok(); }
    ScopedAStatus startNmea() override { return ScopedAStatus::ok(); }
    ScopedAStatus stopNmea() override { return ScopedAStatus::ok(); }
private:
    VsockClient v_;
};
}
int main() {
    auto s = ndk::SharedRefBase::make<personaphone::guest::VirtGnss>();
    AServiceManager_addService(s->asBinder().get(),
        "android.hardware.gnss.IGnss/default");
    ABinderProcess_joinThreadPool();
    return 0;
}
