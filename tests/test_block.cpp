// Tests for blocks and their occupancy sensors (requirement R6, fail-safe sensor).
#include <gtest/gtest.h>

#include "Block.h"

using sim::Block;
using sim::SensorReading;

TEST(Block, EmptyBlockReportsClear) {
    Block b(0);
    EXPECT_FALSE(b.isOccupied());
    EXPECT_EQ(b.readSensor(), SensorReading::Clear);
    EXPECT_TRUE(b.reportsClear());
}

TEST(Block, OccupiedBlockReportsOccupied) {
    Block b(0);
    b.enter("T1");
    EXPECT_EQ(b.readSensor(), SensorReading::Occupied);
    EXPECT_FALSE(b.reportsClear());
    b.leave("T1");
    EXPECT_TRUE(b.reportsClear());
}

TEST(Block, FailedSensorIsNeverTreatedAsClear) {
    Block b(0);  // physically empty...
    b.setSensorFailed(true);
    EXPECT_EQ(b.readSensor(), SensorReading::Fault);
    EXPECT_FALSE(b.reportsClear());  // ...but the system must assume a train is there
}

TEST(Block, CountsEveryTrainInside) {
    // The interlocking should never let this happen, but the block must be
    // able to record it so the safety monitor can catch it.
    Block b(0);
    b.enter("T1");
    b.enter("T2");
    EXPECT_EQ(b.occupantCount(), 2);
    EXPECT_EQ(b.occupantLabel(), "T1+T2");
}
