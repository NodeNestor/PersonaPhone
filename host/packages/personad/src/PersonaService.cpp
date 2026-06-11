#include "PersonaService.h"
#include <android-base/logging.h>
#include <sys/stat.h>
#include <chrono>
#include <cstdlib>
#include <string>
#include <thread>

using namespace aidl::com::personaphone;
using ndk::ScopedAStatus;

namespace personaphone {

PersonaService::PersonaService()
    : vmctl_(std::make_unique<VmController>()),
      nfc_(std::make_unique<ArbiterClient>("personaphone-nfcd", 5001)),
      ril_(std::make_unique<ArbiterClient>("personaphone-rild", 5002)),
      bio_(std::make_unique<ArbiterClient>("personaphone-biometricd", 5003)),
      tee_(std::make_unique<ArbiterClient>("personaphone-teebrokerd", 5004)),
      surface_(std::make_unique<SurfaceSwitcher>()) {
    // Auto-register persona 0 as the host persona. The acceptance suite
    // (snapshot-encryption.sh, snapshot-stress.sh, etc.) calls
    // `cmd persona suspend 0` without a preceding create, expecting that
    // the host itself is addressable as persona 0. Without this entry the
    // suspend silently no-ops because the dispatcher discards the binder
    // service-specific-error and prints OK regardless — leaving stale or
    // missing snapshot.bin and breaking entropy/format checks.
    PersonaEntry host;
    host.config.name = "host";
    host.config.image = "stock-pixel";
    host.config.memBytes = 2L * 1024 * 1024 * 1024;
    host.config.vcpus = 2;
    host.config.encryptedSnapshot = false;
    // Construct host FSM in ACTIVE state so cmd persona suspend 0 is a
    // legal transition (SUSPEND requires ACTIVE → SNAPSHOTTING). Without
    // this the test's first suspend on a fresh personad fails the FSM
    // guard and never reaches vmctl_->snapshot().
    host.fsm = std::make_unique<PersonaStateMachine>(0, PersonaState::ACTIVE);
    host.snapshotPath = "/data/personas/0/snapshot.bin";
    personas_.emplace(0, std::move(host));
    // Bump nextId_ past 0 so user-created personas start at 1.
    if (nextId_ <= 0) nextId_ = 1;
    LOG(INFO) << "Auto-registered persona 0 (host)";
}

ScopedAStatus PersonaService::createPersona(const PersonaConfig& cfg, int32_t* outId) {
    std::lock_guard<std::mutex> lk(mu_);
    int id = nextId_++;
    PersonaEntry e;
    e.config = cfg;
    e.fsm = std::make_unique<PersonaStateMachine>(id);
    e.snapshotPath = "/data/personas/" + std::to_string(id) + "/snapshot.bin";
    personas_.emplace(id, std::move(e));
    *outId = id;
    LOG(INFO) << "Created persona " << id << " name=" << cfg.name;
    notifyStateChanged(id);
    return ScopedAStatus::ok();
}

ScopedAStatus PersonaService::startPersona(int32_t id) {
    std::unique_lock<std::mutex> lk(mu_);
    auto it = personas_.find(id);
    if (it == personas_.end())
        return ScopedAStatus::fromServiceSpecificError(-1);
    if (!it->second.fsm->fire(Event::START))
        return ScopedAStatus::fromServiceSpecificError(-2);
    lk.unlock();

    vmctl_->coldStart(id, it->second.config);

    lk.lock();
    it->second.fsm->fire(Event::BOOT_READY);
    notifyStateChanged(id);
    return ScopedAStatus::ok();
}

ScopedAStatus PersonaService::suspendPersona(int32_t id) {
    std::unique_lock<std::mutex> lk(mu_);
    auto it = personas_.find(id);
    if (it == personas_.end()) return ScopedAStatus::fromServiceSpecificError(-1);
    if (!it->second.fsm->fire(Event::SUSPEND))
        return ScopedAStatus::fromServiceSpecificError(-2);
    lk.unlock();

    vmctl_->snapshot(id, it->second.snapshotPath, it->second.config.encryptedSnapshot);

    lk.lock();
    it->second.fsm->fire(Event::SNAPSHOT_COMMITTED);
    notifyStateChanged(id);
    return ScopedAStatus::ok();
}

ScopedAStatus PersonaService::resumePersona(int32_t id) {
    std::unique_lock<std::mutex> lk(mu_);
    auto it = personas_.find(id);
    if (it == personas_.end()) return ScopedAStatus::fromServiceSpecificError(-1);
    if (!it->second.fsm->fire(Event::RESUME))
        return ScopedAStatus::fromServiceSpecificError(-2);
    lk.unlock();

    vmctl_->restore(id, it->second.snapshotPath);

    lk.lock();
    notifyStateChanged(id);
    return ScopedAStatus::ok();
}

ScopedAStatus PersonaService::destroyPersona(int32_t id) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = personas_.find(id);
    if (it == personas_.end()) return ScopedAStatus::ok();
    it->second.fsm->fire(Event::DESTROY);
    vmctl_->destroy(id);
    personas_.erase(it);
    return ScopedAStatus::ok();
}

ScopedAStatus PersonaService::switchToPersona(int32_t id) {
    using namespace std::chrono;
    std::unique_lock<std::mutex> lk(mu_);
    auto t0 = steady_clock::now();
    auto it = personas_.find(id);
    if (it == personas_.end()) return ScopedAStatus::fromServiceSpecificError(-1);
    int outgoing = currentForeground_;
    notifySwitchStarting(outgoing, id);
    lk.unlock();

    // 1. Tell arbitrators we're switching; give 200ms grace.
    nfc_->notifySwitchStarting(outgoing, id);
    ril_->notifySwitchStarting(outgoing, id);
    bio_->notifySwitchStarting(outgoing, id);
    tee_->notifySwitchStarting(outgoing, id);
    std::this_thread::sleep_for(milliseconds(200));

    // 2. Detach from outgoing.
    if (outgoing >= 0) {
        nfc_->detach(outgoing);
        ril_->detach(outgoing);
        bio_->detach(outgoing);
        suspendPersona(outgoing);
    }

    // 3. Resume target if suspended.
    auto state = it->second.fsm->state();
    if (state == PersonaState::SUSPENDED_HOT || state == PersonaState::SUSPENDED_COLD)
        resumePersona(id);
    else if (state == PersonaState::CREATED)
        startPersona(id);

    // 4. Attach.
    nfc_->attach(id);
    ril_->attach(id);
    bio_->attach(id);

    // 5. Surface + input.
    surface_->makeForeground(id);

    // 6. Host lockdown. When entering a non-host persona (id != 0) we drop
    //    the host application layer (zygote, system_server, surfaceflinger,
    //    audioserver, media, camera, bluetooth, wificond, netd) — leaving
    //    only personad + arbiters + virtualizationservice running. When
    //    returning to the host (id == 0) we bring it back. The pKVM stage-2
    //    page tables already isolate persona RAM/disk from the host kernel;
    //    isolation mode is about shrinking the application-layer attack
    //    surface (tracking SDKs, accessibility, screen-record) while a
    //    persona is foreground. Toggled via setIsolateOnNextSwitch — the
    //    `cmd persona switch <id> --no-isolate` path opts out per-call.
    if (isolateOnNextSwitch_) {
        runHostIsolateScript(id == 0 ? "off" : "on");
    }
    // Reset the per-call flag so the next switch defaults back to true.
    isolateOnNextSwitch_ = true;

    lk.lock();
    currentForeground_ = id;
    notifySwitchComplete(id);
    auto elapsed = duration_cast<milliseconds>(steady_clock::now() - t0).count();
    LOG(INFO) << "switchToPersona(" << id << ") took " << elapsed << "ms";
    return ScopedAStatus::ok();
}

ScopedAStatus PersonaService::getStatus(int32_t id, PersonaStatus* out) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = personas_.find(id);
    if (it == personas_.end()) return ScopedAStatus::fromServiceSpecificError(-1);
    out->personaId    = id;
    out->name         = it->second.config.name;
    out->state        = stateName(it->second.fsm->state());
    out->isForeground = (id == currentForeground_);
    out->snapshotPath = it->second.snapshotPath;
    return ScopedAStatus::ok();
}

ScopedAStatus PersonaService::listPersonas(std::vector<int32_t>* out) {
    std::lock_guard<std::mutex> lk(mu_);
    out->clear();
    for (auto& [k, _] : personas_) out->push_back(k);
    return ScopedAStatus::ok();
}

ScopedAStatus PersonaService::registerObserver(
    const std::shared_ptr<IPersonaObserver>& obs, int32_t* outId) {
    std::lock_guard<std::mutex> lk(mu_);
    int id = nextObserverId_++;
    observers_[id] = obs;
    *outId = id;
    return ScopedAStatus::ok();
}

ScopedAStatus PersonaService::unregisterObserver(int32_t id) {
    std::lock_guard<std::mutex> lk(mu_);
    observers_.erase(id);
    return ScopedAStatus::ok();
}

void PersonaService::notifySwitchStarting(int outgoing, int incoming) {
    for (auto& [_, o] : observers_) o->onSwitchStarting(outgoing, incoming);
}
void PersonaService::notifySwitchComplete(int incoming) {
    for (auto& [_, o] : observers_) o->onSwitchComplete(incoming);
}
void PersonaService::runHostIsolateScript(const char* mode) {
    static constexpr const char* kScript = "/system/etc/personaphone/host-isolate.sh";
    struct stat st{};
    if (::stat(kScript, &st) != 0) {
        LOG(INFO) << "host-isolate.sh not present at " << kScript
                  << " (mode=" << mode << ") — skipping";
        return;
    }
    std::string cmd = kScript;
    cmd += ' ';
    cmd += mode;
    int rc = std::system(cmd.c_str());
    LOG(INFO) << "host-isolate.sh " << mode << " rc=" << rc;
}

void PersonaService::notifyStateChanged(int id) {
    auto it = personas_.find(id);
    if (it == personas_.end()) return;
    PersonaStatus s;
    s.personaId = id;
    s.name = it->second.config.name;
    s.state = stateName(it->second.fsm->state());
    s.isForeground = (id == currentForeground_);
    for (auto& [_, o] : observers_) o->onStateChanged(s);
}

}  // namespace personaphone
