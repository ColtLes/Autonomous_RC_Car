#include "config.hpp"
#include "controller/xbox_controller.hpp"
#include "gpio/rc_pwm_output.hpp"
#include "navigation/navigation.hpp"
#include "tof_sensor/vl53l1x.hpp"
#include "utils/logger.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

// ============================================================
// ToF Sensor Wrapper
// ============================================================

struct TofSensor {
  int id;
  uint8_t mux_channel;
  std::unique_ptr<tof::Vl53l1x> sensor;
};

// ============================================================
// Timestamp Helper
// ============================================================

uint64_t getTimestampMilliseconds() {
  return static_cast<uint64_t>(
      std::chrono::duration_cast<std::chrono::milliseconds>(
          std::chrono::steady_clock::now().time_since_epoch())
          .count());
}

// ============================================================
// Navigation Helpers
// ============================================================

bool allTofSensorsReady(const std::array<bool, 7> &valid) {
  for (const bool sensor_valid : valid) {
    if (!sensor_valid) {
      return false;
    }
  }

  return true;
}

navigation::TofNavigator::Distances
buildNavigationDistances(const std::array<float, 7> &sensor_distances) {
  /*
   * Physical sensor layout:
   *
   * ID 6 = left  60 degrees
   * ID 5 = left  30 degrees
   * ID 4 = left  15 degrees
   * ID 0 = center  0 degrees
   * ID 3 = right 15 degrees
   * ID 2 = right 30 degrees
   * ID 1 = right 60 degrees
   *
   * TofNavigator expects:
   *
   * -60, -30, -15, 0, +15, +30, +60
   */

  return {
      sensor_distances[6], sensor_distances[5], sensor_distances[4],
      sensor_distances[0], sensor_distances[3], sensor_distances[2],
      sensor_distances[1],
  };
}

// ============================================================
// Main
// ============================================================

int main() {
  // ========================================================
  // Components
  // ========================================================

  std::unique_ptr<controller::XboxController> controller;

  std::unique_ptr<gpio::RcPwmOutput> steering;

  std::unique_ptr<gpio::RcPwmOutput> motor;

  std::unique_ptr<navigation::TofNavigator> navigator;

  std::vector<TofSensor> tof_sensors;

  // ========================================================
  // Latest ToF State
  // ========================================================

  /*
   * Indexed by physical sensor ID.
   *
   * These are NOT in navigator angle order.
   */
  std::array<float, 7> tof_distances_m = {
      0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,
  };

  std::array<bool, 7> tof_valid = {
      false, false, false, false, false, false, false,
  };

  // ========================================================
  // Log Files
  // ========================================================

  std::unordered_map<int, std::ofstream> tof_log_files;

  std::ofstream steering_log_file;

  std::ofstream navigation_log_file;

  // ========================================================
  // Logging Setup
  // ========================================================

  if (config::ENABLE_FILE_LOGGING) {
    try {
      std::filesystem::create_directories(config::LOG_DIRECTORY);

      const std::filesystem::path log_path =
          std::filesystem::absolute(config::LOG_DIRECTORY);

      Logger::info("Current working directory: " +
                   std::filesystem::current_path().string());

      Logger::info("Log directory: " + log_path.string());
    } catch (const std::exception &e) {
      Logger::error("Failed to create log directory: " + std::string(e.what()));
    }

    // ----------------------------------------------------
    // Controller Log
    // ----------------------------------------------------

    const std::string steering_log_path =
        config::LOG_DIRECTORY + "/steering.csv";

    steering_log_file.open(steering_log_path, std::ios::out | std::ios::trunc);

    if (steering_log_file.is_open()) {
      steering_log_file << "timestamp_ms,"
                        << "steering,"
                        << "left_trigger,"
                        << "right_trigger,"
                        << "b_button,"
                        << "a_button\n";

      steering_log_file.flush();

      Logger::info("Steering logging enabled: " +
                   std::filesystem::absolute(steering_log_path).string());
    } else {
      Logger::error("Could not open steering log file: " + steering_log_path);
    }

    // ----------------------------------------------------
    // Navigation Log
    // ----------------------------------------------------

    const std::string navigation_log_path =
        config::LOG_DIRECTORY + "/navigation.csv";

    navigation_log_file.open(navigation_log_path,
                             std::ios::out | std::ios::trunc);

    if (navigation_log_file.is_open()) {
      navigation_log_file << "timestamp_ms,"
                          << "steering,"
                          << "throttle,"
                          << "target_angle_deg,"
                          << "front_distance_m,"
                          << "closest_distance_m,"
                          << "emergency_stop\n";

      navigation_log_file.flush();

      Logger::info("Navigation logging enabled: " +
                   std::filesystem::absolute(navigation_log_path).string());
    } else {
      Logger::error("Could not open navigation log file: " +
                    navigation_log_path);
    }
  }

  // ========================================================
  // ToF Sensors
  // ========================================================

  for (const auto &pair : config::ENABLED_TOF_SENSORS) {

    const int sensor_id = pair.first;

    const std::string &sensor_name = pair.second;

    // ----------------------------------------------------
    // Validate Sensor ID
    // ----------------------------------------------------

    if (sensor_id < 0 || sensor_id >= 7) {

      Logger::error("Invalid ToF sensor ID: " + std::to_string(sensor_id));

      continue;
    }

    const uint8_t mux_channel = static_cast<uint8_t>(sensor_id);

    // ----------------------------------------------------
    // Create Sensor Log File
    // ----------------------------------------------------

    if (config::ENABLE_FILE_LOGGING) {
      const std::string log_path =
          config::LOG_DIRECTORY + "/tof_sensor_" + sensor_name + ".csv";

      std::ofstream log_file(log_path, std::ios::out | std::ios::trunc);

      if (log_file.is_open()) {
        log_file << "timestamp_ms,"
                 << "distance_mm,"
                 << "distance_m\n";

        log_file.flush();

        tof_log_files.emplace(sensor_id, std::move(log_file));

        Logger::info("ToF sensor " + std::to_string(sensor_id) +
                     " logging enabled: " +
                     std::filesystem::absolute(log_path).string());
      } else {
        Logger::error("Could not create ToF log file: " + log_path);
      }
    }

    // ----------------------------------------------------
    // Initialize Sensor
    // ----------------------------------------------------

    try {
      tof::Vl53l1x::selectMuxChannel(mux_channel);

      auto sensor = std::make_unique<tof::Vl53l1x>(
          config::TOF_I2C_ADDRESS, config::TOF_TIMING_BUDGET_MS);

      sensor->start();

      tof_sensors.push_back(TofSensor{
          sensor_id,
          mux_channel,
          std::move(sensor),
      });

      Logger::info("ToF sensor " + std::to_string(sensor_id) +
                   " enabled on mux channel " + std::to_string(mux_channel));

    } catch (const std::exception &e) {
      Logger::error("Failed to initialize ToF sensor " +
                    std::to_string(sensor_id) + " on mux channel " +
                    std::to_string(mux_channel) + ": " + e.what());
    }
  }

  // ========================================================
  // Controller
  // ========================================================

  if (config::CONTROL_MODE == config::ControlMode::CONTROLLER &&
      config::ENABLE_CONTROLLER) {

    controller =
        std::make_unique<controller::XboxController>(config::CONTROLLER_DEVICE);

    Logger::info("Control mode: CONTROLLER");
  }

  // ========================================================
  // Navigation
  // ========================================================

  if (config::CONTROL_MODE == config::ControlMode::NAVIGATION) {

    navigator = std::make_unique<navigation::TofNavigator>();

    Logger::info("Control mode: NAVIGATION");
  }

  // ========================================================
  // Steering Servo
  // ========================================================

  if (config::ENABLE_STEERING) {
    steering = std::make_unique<gpio::RcPwmOutput>(
        config::PWM_CHIP, config::STEERING_PWM_CHANNEL, 1000, 1500, 2000);

    Logger::info("Steering enabled");
  }

  // ========================================================
  // Motor ESC
  // ========================================================

  if (config::ENABLE_MOTOR) {
    motor = std::make_unique<gpio::RcPwmOutput>(
        config::PWM_CHIP, config::MOTOR_PWM_CHANNEL, 1300, 1600, 1900);

    Logger::info("Motor enabled");
  }

  Logger::info("Autonomous application started");

  // ========================================================
  // Main Loop
  // ========================================================

  while (true) {
    const uint64_t timestamp_ms = getTimestampMilliseconds();

    // ====================================================
    // Read ToF Sensors
    // ====================================================

    for (auto &tof_sensor : tof_sensors) {

      try {
        tof::Vl53l1x::selectMuxChannel(tof_sensor.mux_channel);

        if (tof_sensor.sensor->dataReady()) {
          const uint16_t distance_mm = tof_sensor.sensor->readDistanceMm();

          const float distance_m = static_cast<float>(distance_mm) / 1000.0F;

          // --------------------------------------------
          // Save Latest Measurement
          // --------------------------------------------

          tof_distances_m[tof_sensor.id] = distance_m;

          tof_valid[tof_sensor.id] = true;

          // --------------------------------------------
          // Console
          // --------------------------------------------

          std::cout << "Sensor " << tof_sensor.id << ": " << distance_m
                    << " m\n";

          // --------------------------------------------
          // ToF CSV Logging
          // --------------------------------------------

          if (config::ENABLE_FILE_LOGGING) {
            auto log_it = tof_log_files.find(tof_sensor.id);

            if (log_it != tof_log_files.end()) {

              log_it->second << timestamp_ms << "," << distance_mm << ","
                             << std::fixed << std::setprecision(4) << distance_m
                             << "\n";

              log_it->second.flush();
            } else {
              Logger::error("No log file found for ToF sensor " +
                            std::to_string(tof_sensor.id));
            }
          }
        }

      } catch (const std::exception &e) {
        Logger::error("ToF sensor " + std::to_string(tof_sensor.id) +
                      " read failed: " + e.what());
      }
    }

    // ====================================================
    // Controller Mode
    // ====================================================

    if (config::CONTROL_MODE == config::ControlMode::CONTROLLER && controller) {

      controller->update();

      const float steering_command = controller->leftStickX();

      const float left_trigger = controller->leftTrigger();

      const float right_trigger = controller->rightTrigger();

      const int b_button = controller->b();

      const int a_button = controller->a();

      const float throttle_command = right_trigger - left_trigger;

      Logger::debug("Steering: " + std::to_string(steering_command) +

                    " | LT: " + std::to_string(left_trigger) +

                    " | RT: " + std::to_string(right_trigger) +

                    " | B: " + std::to_string(b_button) +

                    " | A: " + std::to_string(a_button));

      // ------------------------------------------------
      // Steering
      // ------------------------------------------------

      if (steering) {
        steering->setNormalized(steering_command);
      }

      // ------------------------------------------------
      // Motor
      // ------------------------------------------------

      if (motor) {
        motor->setNormalized(throttle_command);
      }

      // ------------------------------------------------
      // Controller CSV
      // ------------------------------------------------

      if (config::ENABLE_FILE_LOGGING && steering_log_file.is_open()) {

        steering_log_file << timestamp_ms << "," << std::fixed
                          << std::setprecision(6) << steering_command << ","
                          << left_trigger << "," << right_trigger << ","
                          << b_button << "," << a_button << "\n";

        steering_log_file.flush();
      }
    }

    // ====================================================
    // Navigation Mode
    // ====================================================

    if (config::CONTROL_MODE == config::ControlMode::NAVIGATION && navigator) {

      const bool sensors_ready = allTofSensorsReady(tof_valid);

      // ------------------------------------------------
      // Wait for First Reading From Every Sensor
      // ------------------------------------------------

      if (!sensors_ready && config::REQUIRE_ALL_TOF_SENSORS) {

        if (motor) {
          motor->setNormalized(0.0F);
        }

        if (steering) {
          steering->setNormalized(0.0F);
        }

      } else {

        // --------------------------------------------
        // Convert Physical Sensor Order Into
        // Navigator Angle Order
        // --------------------------------------------

        const auto navigation_distances =
            buildNavigationDistances(tof_distances_m);

        // --------------------------------------------
        // Run Navigation Algorithm
        // --------------------------------------------

        const auto output = navigator->update(navigation_distances);

        // --------------------------------------------
        // Steering Output
        // --------------------------------------------

        if (steering) {
          steering->setNormalized(output.steering);
        }

        // --------------------------------------------
        // Motor Output
        // --------------------------------------------

        if (motor) {
          motor->setNormalized(output.throttle);
        }

        // --------------------------------------------
        // Debug
        // --------------------------------------------

        Logger::debug(
            "NAV | Steering: " + std::to_string(output.steering) +

            " | Throttle: " + std::to_string(output.throttle) +

            " | Target Angle: " + std::to_string(output.target_angle_deg) +

            " | Front: " + std::to_string(output.front_distance_m) +

            " | Closest: " + std::to_string(output.closest_distance_m) +

            " | E-Stop: " + std::to_string(output.emergency_stop));

        // --------------------------------------------
        // Navigation CSV
        // --------------------------------------------

        if (config::ENABLE_FILE_LOGGING && navigation_log_file.is_open()) {

          navigation_log_file
              << timestamp_ms << "," << std::fixed << std::setprecision(6)
              << output.steering << "," << output.throttle << ","
              << output.target_angle_deg << "," << output.front_distance_m
              << "," << output.closest_distance_m << ","
              << output.emergency_stop << "\n";

          navigation_log_file.flush();
        }
      }
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }

  // ========================================================
  // Shutdown
  // ========================================================

  if (motor) {
    motor->setNormalized(0.0F);
  }

  if (steering) {
    steering->setNormalized(0.0F);
  }

  // ========================================================
  // Stop ToF Sensors
  // ========================================================

  for (auto &tof_sensor : tof_sensors) {

    try {
      tof::Vl53l1x::selectMuxChannel(tof_sensor.mux_channel);

      tof_sensor.sensor->stop();

    } catch (const std::exception &e) {
      Logger::error("Failed to stop ToF sensor " +
                    std::to_string(tof_sensor.id) + ": " + e.what());
    }
  }

  // ========================================================
  // Close Log Files
  // ========================================================

  if (steering_log_file.is_open()) {
    steering_log_file.flush();
    steering_log_file.close();
  }

  if (navigation_log_file.is_open()) {
    navigation_log_file.flush();
    navigation_log_file.close();
  }

  for (auto &[sensor_id, log_file] : tof_log_files) {

    if (log_file.is_open()) {
      log_file.flush();
      log_file.close();
    }
  }

  Logger::info("Autonomous application stopped");

  return 0;
}