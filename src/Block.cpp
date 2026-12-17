#include "Block.h"

#include <algorithm>

namespace sim {

std::string sensorName(SensorReading r) {
    switch (r) {
        case SensorReading::Clear:    return "CLEAR";
        case SensorReading::Occupied: return "OCCUPIED";
        case SensorReading::Fault:    return "FAULT";
    }
    return "FAULT";
}

Block::Block(int id) : id_(id) {}

void Block::enter(const std::string& trainId) {
    // We deliberately allow a second train in here. Preventing that is the
    // interlocking's job, and the safety monitor (Interlocking::safetyOk)
    // must be able to see it if the interlocking ever gets it wrong.
    occupants_.push_back(trainId);
}

void Block::leave(const std::string& trainId) {
    auto it = std::find(occupants_.begin(), occupants_.end(), trainId);
    if (it != occupants_.end()) occupants_.erase(it);
}

std::string Block::occupantLabel() const {
    std::string label;
    for (const auto& t : occupants_) {
        if (!label.empty()) label += "+";
        label += t;
    }
    return label;
}

SensorReading Block::readSensor() const {
    if (sensorFailed_) return SensorReading::Fault;
    return isOccupied() ? SensorReading::Occupied : SensorReading::Clear;
}

}  // namespace sim
