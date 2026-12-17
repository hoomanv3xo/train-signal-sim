// main.cpp
// Command line entry point.
//
//   train_sim <config-file> [--log <file.csv>] [--until <tick>] [--quiet]
//
//   --log    where to write the CSV log (default: run_log.csv)
//   --until  stop after this tick, even if the config asks for more
//            (used by scripts/replay_fault.py to replay up to a fault)
//   --quiet  do not print the track each tick
//
// Exit codes: 0 = ran fine, 1 = bad arguments or config, 2 = safety violation.
#include <iostream>
#include <string>

#include "Config.h"
#include "CsvLogger.h"
#include "Interlocking.h"

namespace {

void printUsage() {
    std::cerr << "usage: train_sim <config-file> [--log <file.csv>] "
                 "[--until <tick>] [--quiet]\n";
}

void printTick(const sim::Interlocking& sim) {
    std::cout << "tick " << sim.currentTick() << ":\t" << sim.renderTrack() << '\n';
    for (const auto& e : sim.lastEvents()) std::cout << "\t  - " << e << '\n';
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string configPath;
    std::string logPath = "run_log.csv";
    int until = -1;
    bool quiet = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--log" && i + 1 < argc) {
            logPath = argv[++i];
        } else if (arg == "--until" && i + 1 < argc) {
            try {
                until = std::stoi(argv[++i]);
            } catch (const std::exception&) {
                std::cerr << "--until needs a whole number\n";
                return 1;
            }
        } else if (arg == "--quiet") {
            quiet = true;
        } else if (arg == "--help" || arg == "-h") {
            printUsage();
            return 0;
        } else if (configPath.empty() && arg.rfind("--", 0) != 0) {
            configPath = arg;
        } else {
            printUsage();
            return 1;
        }
    }
    if (configPath.empty()) {
        printUsage();
        return 1;
    }

    try {
        sim::SimConfig cfg = sim::loadConfigFile(configPath);
        sim::Interlocking sim = sim::buildInterlocking(cfg);
        sim::CsvLogger logger(logPath);

        int lastTick = cfg.ticks;
        if (until >= 0 && until < lastTick) lastTick = until;

        logger.logTick(sim);              // tick 0 = starting position
        if (!quiet) printTick(sim);

        while (sim.currentTick() < lastTick && !sim.allTrainsExited()) {
            sim.step();
            logger.logTick(sim);
            if (!quiet) printTick(sim);
        }

        std::cout << "Finished at tick " << sim.currentTick()
                  << ". Log written to " << logPath << ".\n";
        if (sim.safetyViolations() > 0) {
            std::cout << "SAFETY VIOLATIONS: " << sim.safetyViolations() << '\n';
            return 2;
        }
        std::cout << "Safety check passed: never more than one train per block.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
}
