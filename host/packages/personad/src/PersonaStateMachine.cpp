#include "PersonaStateMachine.h"

namespace personaphone {

const char* stateName(PersonaState s) {
    switch (s) {
        case PersonaState::CREATED:        return "CREATED";
        case PersonaState::BOOTING:        return "BOOTING";
        case PersonaState::ACTIVE:         return "ACTIVE";
        case PersonaState::SNAPSHOTTING:   return "SNAPSHOTTING";
        case PersonaState::SUSPENDED_HOT:  return "SUSPENDED_HOT";
        case PersonaState::SUSPENDED_COLD: return "SUSPENDED_COLD";
        case PersonaState::DESTROYED:      return "DESTROYED";
        case PersonaState::CRASHED:        return "CRASHED";
    }
    return "?";
}

static const std::vector<Transition> kTransitions = {
    {PersonaState::CREATED,        Event::START,              PersonaState::BOOTING},
    {PersonaState::BOOTING,        Event::BOOT_READY,         PersonaState::ACTIVE},
    {PersonaState::ACTIVE,         Event::SUSPEND,            PersonaState::SNAPSHOTTING},
    {PersonaState::SNAPSHOTTING,   Event::SNAPSHOT_COMMITTED, PersonaState::SUSPENDED_HOT},
    {PersonaState::SUSPENDED_HOT,  Event::EVICT,              PersonaState::SUSPENDED_COLD},
    {PersonaState::SUSPENDED_HOT,  Event::RESUME,             PersonaState::ACTIVE},
    {PersonaState::SUSPENDED_COLD, Event::RESUME,             PersonaState::ACTIVE},
    // CRASH is legal from any non-terminal state.
    {PersonaState::BOOTING,        Event::CRASH,              PersonaState::CRASHED},
    {PersonaState::ACTIVE,         Event::CRASH,              PersonaState::CRASHED},
    {PersonaState::SNAPSHOTTING,   Event::CRASH,              PersonaState::CRASHED},
    {PersonaState::SUSPENDED_HOT,  Event::CRASH,              PersonaState::CRASHED},
    {PersonaState::SUSPENDED_COLD, Event::CRASH,              PersonaState::CRASHED},
    // DESTROY is legal from any state (idempotent on already-destroyed).
    {PersonaState::CREATED,        Event::DESTROY,            PersonaState::DESTROYED},
    {PersonaState::ACTIVE,         Event::DESTROY,            PersonaState::DESTROYED},
    {PersonaState::SUSPENDED_HOT,  Event::DESTROY,            PersonaState::DESTROYED},
    {PersonaState::SUSPENDED_COLD, Event::DESTROY,            PersonaState::DESTROYED},
    {PersonaState::CRASHED,        Event::DESTROY,            PersonaState::DESTROYED},
};

const std::vector<Transition>& legalTransitions() { return kTransitions; }

bool PersonaStateMachine::fire(Event e) {
    for (const auto& t : kTransitions) {
        if (t.from == state_ && t.on == e) {
            auto prev = state_;
            state_ = t.to;
            if (cb_) cb_(prev, e, state_);
            return true;
        }
    }
    return false;
}

}  // namespace personaphone
