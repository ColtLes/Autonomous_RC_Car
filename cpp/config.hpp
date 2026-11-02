#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace config
{

    // Log Level
    enum class LogLevel
    {
        DEBUG,
        INFO,
        WARN,
        ERROR,
        OFF
    };

    inline LogLevel LOG_LEVEL = LogLevel::DEBUG;
    
    // Camera pipeline for capturing frames
    const std::string CAMERA_PIPELINE =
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
    // Feature Enables
    // ============================================================

    constexpr bool ENABLE_CAMERA = false;
    constexpr bool ENABLE_CONTROLLER = true;
    constexpr bool ENABLE_STEERING = true;
    constexpr bool ENABLE_MOTOR = true;

    // ============================================================
    // ToF Sensors
    // ============================================================

    // Logical sensor numbers: 0-7
    inline const std::vector<int> ENABLED_TOF_SENSORS =
    {
        // 0,
        // 1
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

    inline const std::string PWM_CHIP = "/sys/class/pwm/pwmchip0";

    constexpr int STEERING_PWM_CHANNEL = 3; // GPIO 18

    constexpr int MOTOR_PWM_CHANNEL = 2; // GPIO 19
} // namespace config