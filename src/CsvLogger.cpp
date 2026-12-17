#include "CsvLogger.h"

#include <stdexcept>

namespace sim {

CsvLogger::CsvLogger(const std::string& path) : out_(path) {
    if (!out_) throw std::runtime_error("cannot write log file '" + path + "'");
    out_ << "tick,block,train,sensor,signal\n";
}

void CsvLogger::logTick(const Interlocking& sim) {
    for (int i = 0; i < sim.numBlocks(); ++i) {
        const Block& b = sim.blocks()[i];
        out_ << sim.currentTick() << ','
             << i << ','
             << b.occupantLabel() << ','
             << sensorName(b.readSensor()) << ','
             << aspectName(sim.signals()[i].aspect()) << '\n';
    }
    out_.flush();  // keep the log complete even if the program stops early
}

}  // namespace sim
