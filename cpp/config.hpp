#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

namespace config {

// ============================================================
// File Logging
// ============================================================

constexpr bool ENABLE_FILE_LOGGING = true;

inline const std::string LOG_DIRECTORY = "logs";

// ============================================================
// Log Level
// ============================================================

enum class LogLevel {
  DEBUG,
  INFO,
  WARN,
  ERROR,
  OFF
};

inline LogLevel LOG_LEVEL = LogLevel::DEBUG;

// ============================================================
// Control Mode
// ============================================================

enum class ControlMode {
  CONTROLLER,
  NAVIGATION
};

/*
 * CONTROLLER
 *   Xbox controller directly controls steering and throttle.
 *
 * NAVIGATION
 *   The seven ToF sensors control steering and throttle.
 */
constexpr ControlMode CONTROL_MODE = ControlMode::NAVIGATION;

// ============================================================
// Feature Enables
// ============================================================

constexpr bool ENABLE_CONTROLLER = true;

constexpr bool ENABLE_STEERING = true;

constexpr bool ENABLE_MOTOR = true;

// ============================================================
// ToF Sensors
// ============================================================

/*
 * Physical sensor ID -> TCA9548A channel.
 *
 * Sensor 0 -> center /   0 degrees
 * Sensor 1 -> right  / +60 degrees
 * Sensor 2 -> right  / +30 degrees
 * Sensor 3 -> right  / +15 degrees
 * Sensor 4 -> left   / -15 degrees
 * Sensor 5 -> left   / -30 degrees
 * Sensor 6 -> left   / -60 degrees
 *
 * Positive navigator angles are RIGHT.
 * Negative navigator angles are LEFT.
 */
inline const std::unordered_map<int, std::string> ENABLED_TOF_SENSORS = {
    {0, "tof_forward_0_degrees"},
    {1, "tof_right_60_degrees"},
    {2, "tof_right_30_degrees"},
    {3, "tof_right_15_degrees"},
    {4, "tof_left_15_degrees"},
    {5, "tof_left_30_degrees"},
    {6, "tof_left_60_degrees"}};

constexpr uint16_t TOF_I2C_ADDRESS = 0x52;

constexpr uint16_t TOF_TIMING_BUDGET_MS = 100;

// ============================================================
// Navigation
// ============================================================

/*
 * Navigation will not command the car until every ToF sensor
 * has produced at least one valid reading.
 */
constexpr bool REQUIRE_ALL_TOF_SENSORS = true;

// ============================================================
// Controller
// ============================================================

inline const std::string CONTROLLER_DEVICE = "/dev/input/js1";

// ============================================================
// PWM
// ============================================================

inline const std::string PWM_CHIP = "/sys/class/pwm/pwmchip0";

// GPIO18 -> PWM0_CHAN2
constexpr int STEERING_PWM_CHANNEL = 2;

// GPIO19 -> PWM0_CHAN3
constexpr int MOTOR_PWM_CHANNEL = 3;

} // namespace config