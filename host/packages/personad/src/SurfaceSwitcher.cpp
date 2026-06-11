#include "SurfaceSwitcher.h"
#include <android-base/logging.h>
// libgui/SurfaceComposerClient is stage-2 (real surface z-order routing).
// Stage-1 personad just logs the switch decision — the actual SurfaceFlinger
// integration is gated on Cuttlefish exposing per-pVM virtio-gpu surfaces,
// which requires the patched cvd from Task #22.

namespace personaphone {

SurfaceSwitcher::SurfaceSwitcher() {
    LOG(INFO) << "SurfaceSwitcher: connecting to SurfaceFlinger";
}

void SurfaceSwitcher::makeForeground(int persona) {
    LOG(INFO) << "SurfaceSwitcher.makeForeground(" << persona << ")";
    // Real implementation: each pVM's virtio-gpu output is exposed by crosvm
    // as a SurfaceControl through SurfaceFlinger. We adjust z-order so the
    // target persona's surface is highest, and reroute InputDispatcher to its
    // virtio-input device.
    //
    // android::SurfaceComposerClient::Transaction t;
    // t.setLayer(personaSurfaces_[persona], FOREGROUND_Z);
    // for (auto& [id, sc] : personaSurfaces_)
    //     if (id != persona) t.setLayer(sc, BACKGROUND_Z);
    // t.apply();
}

void SurfaceSwitcher::freezeLastFrame(int persona) {
    LOG(INFO) << "SurfaceSwitcher.freezeLastFrame(" << persona << ")";
}

}  // namespace personaphone
