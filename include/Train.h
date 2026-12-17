// Train.h
// A train on a one-way straight line. It moves at most one block per tick,
// always towards higher block numbers, and leaves the line after the last block.
#pragma once

#include <string>

namespace sim {

enum class TrainState { Moving, Stopped, Exited };

std::string trainStateName(TrainState s);

class Train {
public:
    Train(std::string id, int block);

    const std::string& id() const { return id_; }
    int block() const { return block_; }          // -1 once exited
    TrainState state() const { return state_; }
    bool hasExited() const { return state_ == TrainState::Exited; }

    void moveTo(int block) { block_ = block; state_ = TrainState::Moving; }
    void stop() { state_ = TrainState::Stopped; }
    void exitLine() { block_ = -1; state_ = TrainState::Exited; }

private:
    std::string id_;
    int block_;
    TrainState state_ = TrainState::Stopped;
};

}  // namespace sim
