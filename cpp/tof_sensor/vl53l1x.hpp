#pragma once

#include <cstdint>
#include <string>

extern "C"
{
#include "VL53L1X_api.h"
}

namespace tof
{

class Vl53l1x
{
public:
    // ST's ULD uses 0x52 for the default VL53L1X address.
    explicit Vl53l1x(
        uint16_t i2c_address = 0x52,
        uint16_t timing_budget_ms = 100);

    ~Vl53l1x();

    Vl53l1x(const Vl53l1x&) = delete;
    Vl53l1x& operator=(const Vl53l1x&) = delete;

    // Select a channel on the TCA9548A mux.
    // channel: 0-7
    // mux_address: normally 0x70
    static void selectMuxChannel(
        uint8_t channel,
        uint8_t mux_address = 0x70);

    void start();
    void stop();

    bool dataReady() const;

    uint16_t readDistanceMm();
    float readDistanceMeters();

private:
    void initialize();

    void checkStatus(
        int status,
        const std::string& operation) const;

    uint16_t i2c_address_;
    uint16_t timing_budget_ms_;
    bool ranging_{false};
};

} // namespace tof