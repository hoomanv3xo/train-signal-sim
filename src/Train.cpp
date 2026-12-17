#include "Train.h"

#include <utility>

namespace sim {

std::string trainStateName(TrainState s) {
    switch (s) {
        case TrainState::Moving:  return "MOVING";
        case TrainState::Stopped: return "STOPPED";
        case TrainState::Exited:  return "EXITED";
    }
    return "STOPPED";
}

Train::Train(std::string id, int block) : id_(std::move(id)), block_(block) {}

}  // namespace sim
