#pragma once
#include <aidl/com/personaphone/BnPersonaService.h>
#include <aidl/com/personaphone/IPersonaObserver.h>
#include <memory>
#include <mutex>
#include <unordered_map>
#include "PersonaStateMachine.h"
#include "VmController.h"
#include "ArbiterClient.h"
#include "SurfaceSwitcher.h"

namespace personaphone {

class PersonaService : public aidl::com::personaphone::BnPersonaService {
public:
    PersonaService();
    ~PersonaService() override = default;

    ::ndk::ScopedAStatus createPersona(
        const aidl::com::personaphone::PersonaConfig& cfg, int32_t* outId) override;
    ::ndk::ScopedAStatus startPersona(int32_t id) override;
    ::ndk::ScopedAStatus suspendPersona(int32_t id) override;
    ::ndk::ScopedAStatus resumePersona(int32_t id) override;
    ::ndk::ScopedAStatus destroyPersona(int32_t id) override;
    ::ndk::ScopedAStatus switchToPersona(int32_t id) override;
    ::ndk::ScopedAStatus getStatus(
        int32_t id, aidl::com::personaphone::PersonaStatus* outStatus) override;
    ::ndk::ScopedAStatus listPersonas(std::vector<int32_t>* out) override;
    ::ndk::ScopedAStatus registerObserver(
        const std::shared_ptr<aidl::com::personaphone::IPersonaObserver>& obs,
        int32_t* outId) override;
    ::ndk::ScopedAStatus unregisterObserver(int32_t id) override;

    // Set by the `cmd persona switch` shell handler before each call so
    // switchToPersona can honour --no-isolate without changing the AIDL
    // signature. Defaults to true at construction (the safe default is to
    // lock the host whenever we leave it).
    void setIsolateOnNextSwitch(bool v) { isolateOnNextSwitch_ = v; }

private:
    // Invoke /system/etc/personaphone/host-isolate.sh with "on" / "off".
    // No-op + log when the script is missing (e.g. /system hot-swap during
    // dev) so unit-style tests don't have to stage the script.
    void runHostIsolateScript(const char* mode);

    struct PersonaEntry {
        aidl::com::personaphone::PersonaConfig config;
        std::unique_ptr<PersonaStateMachine> fsm;
        std::string snapshotPath;
    };

    void notifySwitchStarting(int outgoing, int incoming);
    void notifySwitchComplete(int incoming);
    void notifyStateChanged(int id);

    std::mutex mu_;
    int nextId_{0};
    int currentForeground_{-1};
    int nextObserverId_{0};
    bool isolateOnNextSwitch_{true};
    std::unordered_map<int, PersonaEntry> personas_;
    std::unordered_map<int, std::shared_ptr<aidl::com::personaphone::IPersonaObserver>> observers_;

    std::unique_ptr<VmController>   vmctl_;
    std::unique_ptr<ArbiterClient>  nfc_;
    std::unique_ptr<ArbiterClient>  ril_;
    std::unique_ptr<ArbiterClient>  bio_;
    std::unique_ptr<ArbiterClient>  tee_;
    std::unique_ptr<SurfaceSwitcher> surface_;
};

}  // namespace personaphone
