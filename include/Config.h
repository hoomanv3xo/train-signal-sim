// Config.h
// Reads a simple text config file. One setting per line, '#' starts a comment:
//
//   blocks 8          # number of track blocks (required)
//   ticks 20          # how many ticks to run (optional, default 20)
//   train T1 3        # a train called T1 starting in block 3
//   fault 5 4 9       # block 5's sensor fails at tick 4, repaired at tick 9
//   fault 6 2         # block 6's sensor fails at tick 2, never repaired
//
// Bad lines throw ConfigError with the line number, so mistakes are easy to find.
#pragma once

#include <istream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Interlocking.h"

namespace sim {

struct TrainSpec {
    std::string id;
    int block;
};

struct SimConfig {
    int blocks = 0;
    int ticks = 20;
    std::vector<TrainSpec> trains;
    std::vector<FaultInjection> faults;
};

class ConfigError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

SimConfig parseConfig(std::istream& in);
SimConfig loadConfigFile(const std::string& path);

// Build a ready-to-run Interlocking from a config.
Interlocking buildInterlocking(const SimConfig& cfg);

}  // namespace sim
