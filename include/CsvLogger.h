// CsvLogger.h
// Writes the state of every block at every tick to a CSV file:
//
//   tick,block,train,sensor,signal
//   0,0,T2,OCCUPIED,RED
//   0,1,,CLEAR,GREEN
//
// One row per block per tick makes the log easy to filter in Python, Perl,
// Excel or pandas, and lets a script rebuild the track at any tick.
#pragma once

#include <fstream>
#include <string>

#include "Interlocking.h"

namespace sim {

class CsvLogger {
public:
    // Throws std::runtime_error if the file cannot be created.
    explicit CsvLogger(const std::string& path);

    void logTick(const Interlocking& sim);

private:
    std::ofstream out_;
};

}  // namespace sim
