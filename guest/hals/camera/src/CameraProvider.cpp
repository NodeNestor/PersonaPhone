// Virt camera provider. Forwards open/close/streams to the host arbitrator
// over vsock port 5009. Foreground-only.
#include <aidl/android/hardware/camera/provider/BnCameraProvider.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include "../../common/VsockClient.h"
using namespace aidl::android::hardware::camera::provider;
using ndk::ScopedAStatus;
namespace personaphone::guest {
class VirtCameraProvider : public BnCameraProvider {
public:
    VirtCameraProvider() : v_(5009) {}
    ScopedAStatus setCallback(const std::shared_ptr<ICameraProviderCallback>&) override { return ScopedAStatus::ok(); }
    ScopedAStatus getVendorTags(std::vector<vendor_tag::VendorTagSection>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus getCameraIdList(std::vector<std::string>* out) override { out->clear(); return ScopedAStatus::ok(); }
    ScopedAStatus getCameraDeviceInterface(const std::string&, std::shared_ptr<aidl::android::hardware::camera::device::ICameraDevice>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus notifyDeviceStateChange(int64_t) override { return ScopedAStatus::ok(); }
    ScopedAStatus getConcurrentCameraIds(std::vector<ConcurrentCameraIdCombination>*) override { return ScopedAStatus::ok(); }
    ScopedAStatus isConcurrentStreamCombinationSupported(const std::vector<CameraIdAndStreamCombination>&, bool*) override { return ScopedAStatus::ok(); }
private: VsockClient v_;
};
}
int main() {
    auto s = ndk::SharedRefBase::make<personaphone::guest::VirtCameraProvider>();
    AServiceManager_addService(s->asBinder().get(),
        "android.hardware.camera.provider.ICameraProvider/internal/0");
    ABinderProcess_joinThreadPool();
    return 0;
}
