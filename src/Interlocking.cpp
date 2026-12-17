#include "Interlocking.h"

#include <algorithm>
#include <stdexcept>

namespace sim {

Interlocking::Interlocking(int numBlocks) {
    if (numBlocks < 2) {
        throw std::invalid_argument("a track needs at least 2 blocks");
    }
    for (int i = 0; i < numBlocks; ++i) {
        blocks_.emplace_back(i);
        signals_.emplace_back(i);
    }
    updateSignals();
}

void Interlocking::addTrain(const std::string& id, int block) {
    if (block < 0 || block >= numBlocks()) {
        throw std::invalid_argument("train " + id + ": block " +
                                    std::to_string(block) + " is off the track");
    }
    if (findTrain(id) != nullptr) {
        throw std::invalid_argument("train " + id + " is already on the track");
    }
    if (blocks_[block].isOccupied()) {
        throw std::invalid_argument("train " + id + ": block " +
                                    std::to_string(block) + " already has a train");
    }
    trains_.emplace_back(id, block);
    blocks_[block].enter(id);
    updateSignals();
}

void Interlocking::addFault(const FaultInjection& fault) {
    if (fault.block < 0 || fault.block >= numBlocks()) {
        throw std::invalid_argument("fault: block " + std::to_string(fault.block) +
                                    " is off the track");
    }
    if (fault.startTick < 1) {
        throw std::invalid_argument("fault: start tick must be 1 or later");
    }
    if (fault.endTick != -1 && fault.endTick <= fault.startTick) {
        throw std::invalid_argument("fault: repair tick must be after the start tick");
    }
    faults_.push_back(fault);
}

const Train* Interlocking::findTrain(const std::string& id) const {
    for (const auto& t : trains_) {
        if (t.id() == id) return &t;
    }
    return nullptr;
}

bool Interlocking::allTrainsExited() const {
    return std::all_of(trains_.begin(), trains_.end(),
                       [](const Train& t) { return t.hasExited(); });
}

void Interlocking::step() {
    ++tick_;
    events_.clear();
    applyFaults();
    updateSignals();   // decide signals from what sensors report right now
    moveTrains();      // trains obey those signals
    updateSignals();   // refresh so the log shows signals for the new positions

    if (!safetyOk()) {
        ++safetyViolations_;
        events_.push_back("SAFETY VIOLATION: a block holds more than one train");
    }
}

void Interlocking::applyFaults() {
    for (const auto& f : faults_) {
        Block& b = blocks_[f.block];
        if (tick_ == f.startTick) {
            b.setSensorFailed(true);
            events_.push_back("Sensor on block " + std::to_string(f.block) + " failed");
        }
        if (tick_ == f.endTick) {
            b.setSensorFailed(false);
            events_.push_back("Sensor on block " + std::to_string(f.block) + " repaired");
        }
    }
}

void Interlocking::updateSignals() {
    const int n = numBlocks();
    for (int i = 0; i < n; ++i) {
        bool nextClear = blocks_[i].reportsClear();
        // Past the last block the train simply leaves the line, so we treat
        // "beyond the end" as clear.
        bool afterClear = (i + 1 < n) ? blocks_[i + 1].reportsClear() : true;
        signals_[i].setAspect(Signal::decide(nextClear, afterClear));
    }
}

void Interlocking::moveTrains() {
    // Move the front-most train first. Signals were set before any train
    // moved, so a block vacated this tick still shows RED behind it until
    // next tick. That keeps a one-block gap and is the cautious choice.
    std::vector<Train*> order;
    for (auto& t : trains_) {
        if (!t.hasExited()) order.push_back(&t);
    }
    std::sort(order.begin(), order.end(),
              [](const Train* a, const Train* b) { return a->block() > b->block(); });

    for (Train* t : order) {
        const int from = t->block();
        const int to = from + 1;

        if (to == numBlocks()) {  // end of the line
            blocks_[from].leave(t->id());
            t->exitLine();
            events_.push_back(t->id() + " left the line");
            continue;
        }

        const Signal& sig = signals_[to];
        if (sig.aspect() == Aspect::Red) {
            t->stop();
            events_.push_back(t->id() + " held at RED signal S" + std::to_string(to));
            continue;
        }

        blocks_[from].leave(t->id());
        blocks_[to].enter(t->id());
        t->moveTo(to);
    }
}

bool Interlocking::safetyOk() const {
    return std::all_of(blocks_.begin(), blocks_.end(),
                       [](const Block& b) { return b.occupantCount() <= 1; });
}

std::string Interlocking::renderTrack() const {
    std::string out;
    for (int i = 0; i < numBlocks(); ++i) {
        const Block& b = blocks_[i];
        std::string cell = b.occupantLabel();
        if (b.sensorFailed()) cell += cell.empty() ? "!!" : "!";
        // Pad the cell to 4 characters so the columns line up.
        while (cell.size() < 4) cell = (cell.size() % 2 == 0) ? " " + cell : cell + " ";
        if (i > 0) out += " ";
        out += aspectLetter(signals_[i].aspect());
        out += "[" + cell + "]";
    }
    return out;
}

}  // namespace sim
