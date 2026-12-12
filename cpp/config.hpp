#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace config
{

// ============================================================
// File Logging
// ============================================================

constexpr bool ENABLE_FILE_LOGGING = true;

inline const std::string LOG_DIRECTORY =
    "logs";


// ============================================================
// Log Level
// ============================================================

enum class LogLevel
{
    DEBUG,
    INFO,
    WARN,
    ERROR,
    OFF
};

inline LogLevel LOG_LEVEL =
    LogLevel::DEBUG;


// ============================================================
// Feature Enables
// ============================================================

constexpr bool ENABLE_CAMERA =
    false;

constexpr bool ENABLE_CONTROLLER =
    true;

constexpr bool ENABLE_STEERING =
    true;

constexpr bool ENABLE_MOTOR =
    true;


// ============================================================
// Camera
// ============================================================

inline const std::string CAMERA_PIPELINE =
    "libcamerasrc ! "
    "video/x-raw,"
    "colorimetry=bt709,"
    "format=NV12,"
    "width=640,"
    "height=480,"
    "framerate=30/1 ! "
    "queue ! "
    "videoconvert ! "
    "video/x-raw,format=BGR ! "
    "appsink drop=true max-buffers=1 sync=false";


// ============================================================
// ToF Sensors
// ============================================================

// Logical sensor IDs map directly to TCA9548A channels.
//
// Sensor 0 -> mux channel 0
// Sensor 1 -> mux channel 1
// ...
// Sensor 7 -> mux channel 7
//
// Examples:
//
// Only sensor 0:
//     {0}
//
// Sensors 0-3:
//     {0, 1, 2, 3}
//
// Sensors 1, 4, 7:
//     {1, 4, 7}
//
// All sensors:
//     {0, 1, 2, 3, 4, 5, 6, 7}
//
// No sensors:
//     {}
//
inline const std::vector<int> ENABLED_TOF_SENSORS =
{
    0
};


constexpr uint16_t TOF_I2C_ADDRESS =
    0x52;

constexpr uint16_t TOF_TIMING_BUDGET_MS =
    100;


// ============================================================
// Controller
// ============================================================

inline const std::string CONTROLLER_DEVICE =
    "/dev/input/js1";


// ============================================================
// PWM
// ============================================================

inline const std::string PWM_CHIP =
    "/sys/class/pwm/pwmchip0";


// GPIO18 -> PWM0_CHAN2
constexpr int STEERING_PWM_CHANNEL =
    2;


// GPIO19 -> PWM0_CHAN3
constexpr int MOTOR_PWM_CHANNEL =
    3;

} // namespace config