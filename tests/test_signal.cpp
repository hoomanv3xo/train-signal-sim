// Tests for the three-aspect signal rule (requirements R1-R3 in the README).
#include <gtest/gtest.h>

#include "Signal.h"

using sim::Aspect;
using sim::Signal;

TEST(SignalRules, RedWhenProtectedBlockNotClear) {
    EXPECT_EQ(Signal::decide(false, true), Aspect::Red);
    EXPECT_EQ(Signal::decide(false, false), Aspect::Red);
}

TEST(SignalRules, YellowWhenNextClearButBlockAfterNot) {
    EXPECT_EQ(Signal::decide(true, false), Aspect::Yellow);
}

TEST(SignalRules, GreenWhenBothBlocksClear) {
    EXPECT_EQ(Signal::decide(true, true), Aspect::Green);
}

TEST(SignalRules, NewSignalStartsAtRed) {
    Signal s(3);
    EXPECT_EQ(s.aspect(), Aspect::Red);
    EXPECT_EQ(s.protectsBlock(), 3);
}

TEST(SignalRules, AspectNames) {
    EXPECT_EQ(sim::aspectName(Aspect::Red), "RED");
    EXPECT_EQ(sim::aspectName(Aspect::Yellow), "YELLOW");
    EXPECT_EQ(sim::aspectName(Aspect::Green), "GREEN");
    EXPECT_EQ(sim::aspectLetter(Aspect::Yellow), 'Y');
}
