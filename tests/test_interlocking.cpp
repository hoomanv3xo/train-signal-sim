// Tests for the interlocking: signals, train movement and fault handling
// (requirements R1-R7 and R9 in the README).
#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

#include "Interlocking.h"

using sim::Aspect;
using sim::FaultInjection;
using sim::Interlocking;
using sim::TrainState;

namespace {
Aspect aspectAt(const Interlocking& s, int block) {
    return s.signals()[block].aspect();
}
}  // namespace

TEST(Interlocking, SignalsBehindATrainShowRedYellowGreen) {
    Interlocking s(8);
    s.addTrain("T1", 4);
    EXPECT_EQ(aspectAt(s, 4), Aspect::Red);     // protects T1's block
    EXPECT_EQ(aspectAt(s, 3), Aspect::Yellow);  // one block before
    EXPECT_EQ(aspectAt(s, 2), Aspect::Green);
    EXPECT_EQ(aspectAt(s, 5), Aspect::Green);   // ahead of the train
    EXPECT_EQ(aspectAt(s, 7), Aspect::Green);   // end of line counts as clear
}

TEST(Interlocking, TrainMovesOneBlockOnGreen) {
    Interlocking s(5);
    s.addTrain("T1", 0);
    s.step();
    EXPECT_EQ(s.findTrain("T1")->block(), 1);
    EXPECT_EQ(s.findTrain("T1")->state(), TrainState::Moving);
}

TEST(Interlocking, TrainStopsAtRedSignal) {
    Interlocking s(10);
    s.addTrain("T1", 3);
    s.addTrain("T2", 2);  // right behind T1, so signal S3 is RED for T2

    s.step();
    EXPECT_EQ(s.findTrain("T1")->block(), 4);
    EXPECT_EQ(s.findTrain("T2")->block(), 2);  // held at the RED signal
    EXPECT_EQ(s.findTrain("T2")->state(), TrainState::Stopped);

    s.step();  // S3 is now YELLOW, so T2 may go
    EXPECT_EQ(s.findTrain("T2")->block(), 3);
}

TEST(Interlocking, NeverTwoTrainsInOneBlock) {
    // A crowded line plus a sensor fault: lots of trains waiting on each other.
    Interlocking s(14);
    for (int i = 0; i < 6; ++i) s.addTrain("T" + std::to_string(i), i * 2);
    s.addFault({11, 2, 10});

    for (int tick = 0; tick < 60 && !s.allTrainsExited(); ++tick) {
        s.step();
        ASSERT_TRUE(s.safetyOk()) << "two trains in one block at tick " << s.currentTick();
    }
    EXPECT_EQ(s.safetyViolations(), 0);
    EXPECT_TRUE(s.allTrainsExited());
}

TEST(Interlocking, TrainNeverEntersABlockWhoseSignalWasRed) {
    Interlocking s(12);
    s.addTrain("T1", 4);
    s.addTrain("T2", 2);
    s.addTrain("T3", 0);
    s.addFault({7, 1, 6});

    for (int tick = 0; tick < 30 && !s.allTrainsExited(); ++tick) {
        // Remember where each train is now.
        std::vector<int> before;
        for (const auto& t : s.trains()) before.push_back(t.block());

        s.step();

        for (size_t i = 0; i < s.trains().size(); ++i) {
            const auto& t = s.trains()[i];
            if (t.hasExited() || t.block() == before[i]) continue;
            // The train moved into t.block(). That block must have been
            // reported clear when the decision was made, so it cannot have
            // been under a failed sensor.
            EXPECT_FALSE(s.blocks()[t.block()].sensorFailed())
                << t.id() << " entered a block with a failed sensor";
        }
    }
}

TEST(Interlocking, SensorFaultTurnsSignalRed) {
    Interlocking s(8);
    s.addFault({4, 1, -1});
    s.step();
    EXPECT_EQ(aspectAt(s, 4), Aspect::Red);     // fail-safe: treated as occupied
    EXPECT_EQ(aspectAt(s, 3), Aspect::Yellow);
    EXPECT_EQ(aspectAt(s, 5), Aspect::Green);
}

TEST(Interlocking, TrainHeldWhileSensorFailedAndProceedsAfterRepair) {
    Interlocking s(8);
    s.addTrain("T1", 0);
    s.addFault({3, 1, 6});  // fails at tick 1, repaired at tick 6

    for (int i = 0; i < 5; ++i) s.step();       // ticks 1..5
    EXPECT_EQ(s.findTrain("T1")->block(), 2);    // waiting in front of block 3
    EXPECT_EQ(s.findTrain("T1")->state(), TrainState::Stopped);

    s.step();                                    // tick 6: sensor repaired
    EXPECT_EQ(s.findTrain("T1")->block(), 3);
}

TEST(Interlocking, TrainLeavesTheLineAfterLastBlock) {
    Interlocking s(3);
    s.addTrain("T1", 2);
    s.step();
    EXPECT_TRUE(s.findTrain("T1")->hasExited());
    EXPECT_FALSE(s.blocks()[2].isOccupied());
    EXPECT_TRUE(s.allTrainsExited());
}

TEST(Interlocking, SameSetupGivesSameRun) {
    auto build = [] {
        Interlocking s(10);
        s.addTrain("T1", 3);
        s.addTrain("T2", 0);
        s.addFault({6, 2, 7});
        return s;
    };
    Interlocking a = build();
    Interlocking b = build();
    for (int i = 0; i < 20; ++i) {
        a.step();
        b.step();
        ASSERT_EQ(a.renderTrack(), b.renderTrack()) << "runs differ at tick " << a.currentTick();
    }
}

TEST(Interlocking, RenderShowsSignalsTrainsAndFaults) {
    Interlocking s(3);
    s.addTrain("T1", 1);
    EXPECT_EQ(s.renderTrack(), "Y[    ] R[ T1 ] G[    ]");

    s.addFault({2, 1, -1});
    s.step();  // T1 is held by the RED signal in front of the failed block 2
    EXPECT_EQ(s.renderTrack(), "Y[    ] R[ T1 ] R[ !! ]");
}

TEST(Interlocking, RejectsBadSetup) {
    Interlocking s(5);
    s.addTrain("T1", 2);
    EXPECT_THROW(s.addTrain("T2", 2), std::invalid_argument);   // block taken
    EXPECT_THROW(s.addTrain("T3", 5), std::invalid_argument);   // off the track
    EXPECT_THROW(s.addTrain("T1", 0), std::invalid_argument);   // duplicate id
    EXPECT_THROW(s.addFault({1, 0, -1}), std::invalid_argument); // tick 0 not allowed
    EXPECT_THROW(s.addFault({1, 5, 3}), std::invalid_argument);  // repair before start
    EXPECT_THROW(Interlocking(1), std::invalid_argument);
}
