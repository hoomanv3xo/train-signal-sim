// Interlocking.h
// The "brain" of the simulator. Each tick it:
//   1. applies any scheduled sensor faults or repairs,
//   2. sets every signal from what the sensors report,
//   3. lets each train move forward one block if its next signal is not RED,
//   4. sets the signals again so the logged picture matches where trains are.
//
// Safety rules it enforces:
//   - A train never passes a RED signal.
//   - Only a sensor that positively reports CLEAR counts as clear, so a
//     failed sensor makes its block look occupied and its signal shows RED.
// A separate check, safetyOk(), confirms that no block ever holds two trains.
#pragma once

#include <string>
#include <vector>

#include "Block.h"
#include "Signal.h"
#include "Train.h"

namespace sim {

// "The sensor on block `block` fails at tick `startTick` and is repaired at
// tick `endTick`." endTick = -1 means it is never repaired during the run.
struct FaultInjection {
    int block;
    int startTick;
    int endTick = -1;
};

class Interlocking {
public:
    explicit Interlocking(int numBlocks);

    // Setup. Both throw std::invalid_argument on bad input.
    void addTrain(const std::string& id, int block);
    void addFault(const FaultInjection& fault);

    // Advance the simulation by one tick.
    void step();

    // Recompute every signal from the current sensor readings.
    void updateSignals();

    int currentTick() const { return tick_; }
    int numBlocks() const { return static_cast<int>(blocks_.size()); }
    const std::vector<Block>& blocks() const { return blocks_; }
    const std::vector<Signal>& signals() const { return signals_; }
    const std::vector<Train>& trains() const { return trains_; }
    const Train* findTrain(const std::string& id) const;

    bool allTrainsExited() const;

    // True when no block holds more than one train.
    bool safetyOk() const;
    // How many ticks ended with safetyOk() == false (should always be 0).
    int safetyViolations() const { return safetyViolations_; }

    // Human-readable notes about what happened in the last tick,
    // e.g. "T2 held at RED signal S4".
    const std::vector<std::string>& lastEvents() const { return events_; }

    // One-line text picture of the track, for example:
    //   G[    ] Y[    ] R[ T1 ] R[ !! ]
    // Letter = signal at the block entrance, !! = failed sensor.
    std::string renderTrack() const;

private:
    void applyFaults();
    void moveTrains();

    int tick_ = 0;
    std::vector<Block> blocks_;
    std::vector<Signal> signals_;   // signals_[i] protects blocks_[i]
    std::vector<Train> trains_;
    std::vector<FaultInjection> faults_;
    std::vector<std::string> events_;
    int safetyViolations_ = 0;
};

}  // namespace sim
