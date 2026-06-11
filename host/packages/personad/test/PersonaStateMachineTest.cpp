#include "../src/PersonaStateMachine.h"
#include <gtest/gtest.h>

using namespace personaphone;

TEST(PersonaFSM, CreatedThenStart) {
    PersonaStateMachine m(0);
    EXPECT_EQ(m.state(), PersonaState::CREATED);
    EXPECT_TRUE(m.fire(Event::START));
    EXPECT_EQ(m.state(), PersonaState::BOOTING);
    EXPECT_TRUE(m.fire(Event::BOOT_READY));
    EXPECT_EQ(m.state(), PersonaState::ACTIVE);
}

TEST(PersonaFSM, IllegalTransitionsRejected) {
    PersonaStateMachine m(0);
    EXPECT_FALSE(m.fire(Event::BOOT_READY));    // not in BOOTING
    EXPECT_FALSE(m.fire(Event::SNAPSHOT_COMMITTED));
    EXPECT_FALSE(m.fire(Event::RESUME));
    EXPECT_EQ(m.state(), PersonaState::CREATED);
}

TEST(PersonaFSM, SuspendResumeCycle) {
    PersonaStateMachine m(0);
    m.fire(Event::START); m.fire(Event::BOOT_READY);
    EXPECT_TRUE(m.fire(Event::SUSPEND));
    EXPECT_EQ(m.state(), PersonaState::SNAPSHOTTING);
    EXPECT_TRUE(m.fire(Event::SNAPSHOT_COMMITTED));
    EXPECT_EQ(m.state(), PersonaState::SUSPENDED_HOT);
    EXPECT_TRUE(m.fire(Event::EVICT));
    EXPECT_EQ(m.state(), PersonaState::SUSPENDED_COLD);
    EXPECT_TRUE(m.fire(Event::RESUME));
    EXPECT_EQ(m.state(), PersonaState::ACTIVE);
}

TEST(PersonaFSM, CrashFromAnyState) {
    for (auto s : {PersonaState::BOOTING, PersonaState::ACTIVE,
                   PersonaState::SNAPSHOTTING, PersonaState::SUSPENDED_HOT,
                   PersonaState::SUSPENDED_COLD}) {
        PersonaStateMachine m(0, s);
        EXPECT_TRUE(m.fire(Event::CRASH)) << "from " << stateName(s);
        EXPECT_EQ(m.state(), PersonaState::CRASHED);
    }
}
