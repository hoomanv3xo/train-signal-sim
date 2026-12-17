#include "Config.h"

#include <fstream>
#include <sstream>

namespace sim {

namespace {

// Read one whole number from the line, or throw a helpful error.
int readInt(std::istringstream& words, int lineNo, const std::string& what) {
    std::string token;
    if (!(words >> token)) {
        throw ConfigError("line " + std::to_string(lineNo) + ": missing " + what);
    }
    try {
        size_t used = 0;
        int value = std::stoi(token, &used);
        if (used != token.size()) throw std::invalid_argument(token);
        return value;
    } catch (const std::exception&) {
        throw ConfigError("line " + std::to_string(lineNo) + ": " + what +
                          " must be a whole number, got '" + token + "'");
    }
}

void expectEndOfLine(std::istringstream& words, int lineNo) {
    std::string extra;
    if (words >> extra) {
        throw ConfigError("line " + std::to_string(lineNo) +
                          ": unexpected extra text '" + extra + "'");
    }
}

}  // namespace

SimConfig parseConfig(std::istream& in) {
    SimConfig cfg;
    std::string line;
    int lineNo = 0;

    while (std::getline(in, line)) {
        ++lineNo;
        // Strip comments.
        auto hash = line.find('#');
        if (hash != std::string::npos) line.erase(hash);

        std::istringstream words(line);
        std::string keyword;
        if (!(words >> keyword)) continue;  // blank line

        if (keyword == "blocks") {
            cfg.blocks = readInt(words, lineNo, "number of blocks");
            if (cfg.blocks < 2) {
                throw ConfigError("line " + std::to_string(lineNo) +
                                  ": need at least 2 blocks");
            }
        } else if (keyword == "ticks") {
            cfg.ticks = readInt(words, lineNo, "number of ticks");
            if (cfg.ticks < 1) {
                throw ConfigError("line " + std::to_string(lineNo) +
                                  ": ticks must be 1 or more");
            }
        } else if (keyword == "train") {
            TrainSpec t;
            if (!(words >> t.id)) {
                throw ConfigError("line " + std::to_string(lineNo) + ": missing train id");
            }
            t.block = readInt(words, lineNo, "train start block");
            cfg.trains.push_back(t);
        } else if (keyword == "fault") {
            FaultInjection f;
            f.block = readInt(words, lineNo, "fault block");
            f.startTick = readInt(words, lineNo, "fault start tick");
            std::string maybeEnd;
            if (words >> maybeEnd) {
                std::istringstream endWords(maybeEnd);
                f.endTick = readInt(endWords, lineNo, "fault repair tick");
            }
            cfg.faults.push_back(f);
        } else {
            throw ConfigError("line " + std::to_string(lineNo) +
                              ": unknown setting '" + keyword + "'");
        }
        expectEndOfLine(words, lineNo);
    }

    if (cfg.blocks == 0) {
        throw ConfigError("config is missing the 'blocks' setting");
    }
    // Check trains and faults against the track now, so errors are reported
    // as config errors rather than surprising the user mid-run.
    try {
        buildInterlocking(cfg);
    } catch (const std::invalid_argument& e) {
        throw ConfigError(std::string("invalid config: ") + e.what());
    }
    return cfg;
}

SimConfig loadConfigFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) throw ConfigError("cannot open config file '" + path + "'");
    return parseConfig(file);
}

Interlocking buildInterlocking(const SimConfig& cfg) {
    Interlocking sim(cfg.blocks);
    for (const auto& t : cfg.trains) sim.addTrain(t.id, t.block);
    for (const auto& f : cfg.faults) sim.addFault(f);
    return sim;
}

}  // namespace sim
