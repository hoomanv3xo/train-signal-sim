// Block.h
// One section of track. A block knows two different things:
//   1. The truth: which trains are physically inside it.
//   2. What its occupancy sensor (a "track circuit") reports.
// The interlocking only ever sees the sensor, never the truth. Keeping the
// two apart is what lets us inject sensor faults and check the system still
// behaves safely.
#pragma once

#include <string>
#include <vector>

namespace sim {

enum class SensorReading { Clear, Occupied, Fault };

std::string sensorName(SensorReading r);  // "CLEAR", "OCCUPIED", "FAULT"

class Block {
public:
    explicit Block(int id);

    int id() const { return id_; }

    // --- Ground truth -------------------------------------------------
    void enter(const std::string& trainId);
    void leave(const std::string& trainId);
    bool isOccupied() const { return !occupants_.empty(); }
    int occupantCount() const { return static_cast<int>(occupants_.size()); }
    // Train ids joined with '+', or "" when empty (e.g. "T1" or "T1+T2").
    std::string occupantLabel() const;

    // --- Sensor -------------------------------------------------------
    void setSensorFailed(bool failed) { sensorFailed_ = failed; }
    bool sensorFailed() const { return sensorFailed_; }
    SensorReading readSensor() const;

    // Fail-safe rule: only a positive CLEAR reading counts as clear.
    // OCCUPIED and FAULT both mean "treat this block as occupied".
    bool reportsClear() const { return readSensor() == SensorReading::Clear; }

private:
    int id_;
    std::vector<std::string> occupants_;
    bool sensorFailed_ = false;
};

}  // namespace sim
