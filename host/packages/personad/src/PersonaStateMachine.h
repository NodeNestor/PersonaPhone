// Persona lifecycle finite-state machine. Pure data + transitions; no IO.
// Mirrored in tests/sim/persona_fsm.py for cross-language verification.
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <optional>
#include <functional>

namespace personaphone {

enum class PersonaState : uint8_t {
    CREATED,
    BOOTING,
    ACTIVE,
    SNAPSHOTTING,
    SUSPENDED_HOT,
    SUSPENDED_COLD,
    DESTROYED,
    CRASHED,
};

const char* stateName(PersonaState s);

enum class Event : uint8_t {
    START,                  // CREATED → BOOTING
    BOOT_READY,             // BOOTING → ACTIVE
    SUSPEND,                // ACTIVE → SNAPSHOTTING
    SNAPSHOT_COMMITTED,     // SNAPSHOTTING → SUSPENDED_HOT
    EVICT,                  // SUSPENDED_HOT → SUSPENDED_COLD
    RESUME,                 // SUSPENDED_{HOT,COLD} → ACTIVE
    DESTROY,                // any → DESTROYED
    CRASH,                  // any → CRASHED
};

struct Transition {
    PersonaState from;
    Event        on;
    PersonaState to;
};

extern const std::vector<Transition>& legalTransitions();

class PersonaStateMachine {
public:
    explicit PersonaStateMachine(int id, PersonaState s = PersonaState::CREATED)
        : id_(id), state_(s) {}

    PersonaState state() const { return state_; }
    int id() const { return id_; }

    /** Attempt transition. Returns true if legal; false otherwise (state unchanged). */
    bool fire(Event e);

    /** Set a callback invoked on every legal transition. */
    void onTransition(std::function<void(PersonaState, Event, PersonaState)> cb) {
        cb_ = std::move(cb);
    }

private:
    int id_;
    PersonaState state_;
    std::function<void(PersonaState, Event, PersonaState)> cb_;
};

}  // namespace personaphone
