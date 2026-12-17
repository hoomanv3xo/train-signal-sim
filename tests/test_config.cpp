// Tests for reading config files (requirement R8 in the README).
#include <gtest/gtest.h>

#include <sstream>
#include <string>

#include "Config.h"

using sim::ConfigError;
using sim::parseConfig;

namespace {
sim::SimConfig parse(const std::string& text) {
    std::istringstream in(text);
    return parseConfig(in);
}

std::string errorFor(const std::string& text) {
    try {
        parse(text);
    } catch (const ConfigError& e) {
        return e.what();
    }
    return "";
}
}  // namespace

TEST(Config, ReadsAValidFile) {
    auto cfg = parse(
        "# a comment\n"
        "blocks 8\n"
        "ticks 12   # trailing comment\n"
        "\n"
        "train T1 3\n"
        "train T2 0\n"
        "fault 5 2 6\n"
        "fault 6 4\n");
    EXPECT_EQ(cfg.blocks, 8);
    EXPECT_EQ(cfg.ticks, 12);
    ASSERT_EQ(cfg.trains.size(), 2u);
    EXPECT_EQ(cfg.trains[0].id, "T1");
    EXPECT_EQ(cfg.trains[0].block, 3);
    ASSERT_EQ(cfg.faults.size(), 2u);
    EXPECT_EQ(cfg.faults[0].endTick, 6);
    EXPECT_EQ(cfg.faults[1].endTick, -1);  // never repaired
}

TEST(Config, TicksDefaultsTo20) {
    EXPECT_EQ(parse("blocks 4\n").ticks, 20);
}

TEST(Config, UnknownSettingReportsLineNumber) {
    std::string err = errorFor("blocks 4\nspeed 3\n");
    EXPECT_NE(err.find("line 2"), std::string::npos) << err;
    EXPECT_NE(err.find("speed"), std::string::npos) << err;
}

TEST(Config, RejectsNonNumbers) {
    EXPECT_NE(errorFor("blocks ten\n").find("whole number"), std::string::npos);
    EXPECT_NE(errorFor("blocks 4\ntrain T1 2x\n").find("whole number"), std::string::npos);
}

TEST(Config, RejectsMissingBlocks) {
    EXPECT_THROW(parse("train T1 0\n"), ConfigError);
}

TEST(Config, RejectsTrainsThatDoNotFit) {
    EXPECT_THROW(parse("blocks 4\ntrain T1 4\n"), ConfigError);              // off the track
    EXPECT_THROW(parse("blocks 4\ntrain T1 1\ntrain T2 1\n"), ConfigError);  // same block
}

TEST(Config, RejectsExtraText) {
    EXPECT_THROW(parse("blocks 4 5\n"), ConfigError);
}
