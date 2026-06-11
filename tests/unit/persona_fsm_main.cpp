// Self-contained C++17 unit test runner for PersonaStateMachine. Runs
// without gtest so it can build on any plain g++/clang++ box (no AOSP).
#include "PersonaStateMachine.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace personaphone;

#define ASSERT(cond) do { \
  if (!(cond)) { fprintf(stderr, "ASSERT FAIL: %s @ %s:%d\n", #cond, __FILE__, __LINE__); \
                 std::exit(1); } \
  } while (0)

static void test_initial_state() {
    PersonaStateMachine m(0);
    ASSERT(m.state() == PersonaState::CREATED);
}

static void test_normal_lifecycle() {
    PersonaStateMachine m(0);
    ASSERT(m.fire(Event::START));
    ASSERT(m.state() == PersonaState::BOOTING);
    ASSERT(m.fire(Event::BOOT_READY));
    ASSERT(m.state() == PersonaState::ACTIVE);
    ASSERT(m.fire(Event::SUSPEND));
    ASSERT(m.state() == PersonaState::SNAPSHOTTING);
    ASSERT(m.fire(Event::SNAPSHOT_COMMITTED));
    ASSERT(m.state() == PersonaState::SUSPENDED_HOT);
    ASSERT(m.fire(Event::EVICT));
    ASSERT(m.state() == PersonaState::SUSPENDED_COLD);
    ASSERT(m.fire(Event::RESUME));
    ASSERT(m.state() == PersonaState::ACTIVE);
    ASSERT(m.fire(Event::DESTROY));
    ASSERT(m.state() == PersonaState::DESTROYED);
}

static void test_invalid_transitions_rejected() {
    PersonaStateMachine m(0);
    ASSERT(!m.fire(Event::BOOT_READY));
    ASSERT(!m.fire(Event::SNAPSHOT_COMMITTED));
    ASSERT(!m.fire(Event::RESUME));
    ASSERT(m.state() == PersonaState::CREATED);
}

static void test_crash_from_any_state() {
    PersonaState states[] = {PersonaState::BOOTING, PersonaState::ACTIVE,
                             PersonaState::SNAPSHOTTING,
                             PersonaState::SUSPENDED_HOT,
                             PersonaState::SUSPENDED_COLD};
    for (auto s : states) {
        PersonaStateMachine m(0, s);
        ASSERT(m.fire(Event::CRASH));
        ASSERT(m.state() == PersonaState::CRASHED);
    }
}

static void test_destroyed_is_terminal() {
    PersonaStateMachine m(0, PersonaState::DESTROYED);
    ASSERT(!m.fire(Event::START));
    ASSERT(!m.fire(Event::RESUME));
    ASSERT(!m.fire(Event::CRASH));
}

static void test_observer_callback() {
    int n = 0;
    PersonaStateMachine m(0);
    m.onTransition([&](PersonaState, Event, PersonaState) { ++n; });
    m.fire(Event::START);
    m.fire(Event::BOOT_READY);
    m.fire(Event::SUSPEND);
    ASSERT(n == 3);
}

static void test_transition_table_unique() {
    const auto& t = legalTransitions();
    for (size_t i = 0; i < t.size(); ++i) {
        for (size_t j = i + 1; j < t.size(); ++j) {
            if (t[i].from == t[j].from && t[i].on == t[j].on) {
                fprintf(stderr, "duplicate transition entry %zu/%zu\n", i, j);
                std::exit(1);
            }
        }
    }
}

int main() {
    test_initial_state();
    test_normal_lifecycle();
    test_invalid_transitions_rejected();
    test_crash_from_any_state();
    test_destroyed_is_terminal();
    test_observer_callback();
    test_transition_table_unique();
    fprintf(stderr, "OK\n");
    return 0;
}
