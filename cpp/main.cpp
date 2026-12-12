#include "camera/camera.hpp"
#include "config.hpp"
#include "controller/xbox_controller.hpp"
#include "gpio/rc_pwm_output.hpp"
#include "tof_sensor/vl53l1x.hpp"
#include "utils/logger.hpp"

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

#include <opencv2/highgui.hpp>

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
// Main
// ============================================================

int main() {
  // ========================================================
  // Components
  // ========================================================

  std::unique_ptr<camera::Camera> camera;

  std::unique_ptr<controller::XboxController> controller;

  std::unique_ptr<gpio::RcPwmOutput> steering;

  std::unique_ptr<gpio::RcPwmOutput> motor;

  std::vector<TofSensor> tof_sensors;

  // ========================================================
  // Log Files
  // ========================================================

  std::unordered_map<int, std::ofstream> tof_log_files;

  std::ofstream steering_log_file;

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
    // Steering Log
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
  }

  // ========================================================
  // Camera
  // ========================================================

  if (config::ENABLE_CAMERA) {
    camera = std::make_unique<camera::Camera>(config::CAMERA_PIPELINE);

    Logger::info("Camera enabled");
  }

  // ========================================================
  // ToF Sensors
  // ========================================================

  for (const int sensor_id : config::ENABLED_TOF_SENSORS) {
    // ----------------------------------------------------
    // Validate Sensor ID
    // ----------------------------------------------------

    if (sensor_id < 0 || sensor_id > 7) {
      Logger::error("Invalid ToF sensor ID: " + std::to_string(sensor_id));

      continue;
    }

    // Sensor ID maps directly to mux channel.
    const uint8_t mux_channel = static_cast<uint8_t>(sensor_id);

    // ----------------------------------------------------
    // Create Sensor Log File
    // ----------------------------------------------------

    if (config::ENABLE_FILE_LOGGING) {
      const std::string log_path = config::LOG_DIRECTORY + "/tof_sensor_" +
                                   std::to_string(sensor_id) + ".csv";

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

      tof_sensors.push_back(
          TofSensor{sensor_id, mux_channel, std::move(sensor)});

      Logger::info("ToF sensor " + std::to_string(sensor_id) +
                   " enabled on mux channel " + std::to_string(mux_channel));
    } catch (const std::exception &e) {
      Logger::error("Failed to initialize ToF sensor " +
                    std::to_string(sensor_id) + " on mux channel " +
                    std::to_string(mux_channel) + ": " + e.what());
    }
  }

  // ========================================================
  // Xbox Controller
  // ========================================================

  if (config::ENABLE_CONTROLLER) {
    controller =
        std::make_unique<controller::XboxController>(config::CONTROLLER_DEVICE);

    Logger::info("Xbox controller enabled");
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
    // Xbox Controller
    // ====================================================

    if (controller) {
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
      // Steering Output
      // ------------------------------------------------

      if (steering) {
        steering->setNormalized(steering_command);
      }

      // ------------------------------------------------
      // Motor Output
      // ------------------------------------------------

      if (motor) {
        motor->setNormalized(throttle_command);
      }

      // ------------------------------------------------
      // Steering / Controller CSV
      // ------------------------------------------------

      if (config::ENABLE_FILE_LOGGING && steering_log_file.is_open()) {
        steering_log_file << timestamp_ms << "," << std::fixed
                          << std::setprecision(6) << steering_command << ","
                          << left_trigger << "," << right_trigger << ","
                          << b_button << "," << a_button << "\n";

        // Force data to disk immediately.
        steering_log_file.flush();
      }
    }

    // ====================================================
    // ToF Sensors
    // ====================================================

    for (auto &tof_sensor : tof_sensors) {
      try {
        tof::Vl53l1x::selectMuxChannel(tof_sensor.mux_channel);

        if (tof_sensor.sensor->dataReady()) {
          const uint16_t distance_mm = tof_sensor.sensor->readDistanceMm();

          const float distance_m = static_cast<float>(distance_mm) / 1000.0F;

          std::cout << "Sensor " << tof_sensor.id << ": " << distance_m
                    << " m\n";

          // ----------------------------------------
          // ToF CSV Logging
          // ----------------------------------------

          if (config::ENABLE_FILE_LOGGING) {
            auto log_it = tof_log_files.find(tof_sensor.id);

            if (log_it != tof_log_files.end()) {
              log_it->second << timestamp_ms << "," << distance_mm << ","
                             << std::fixed << std::setprecision(4) << distance_m
                             << "\n";

              // Force data to disk immediately.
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
    // Camera
    // ====================================================

    if (camera) {
      cv::Mat frame = camera->read();

      if (!frame.empty()) {
        cv::imshow("RC Car Camera", frame);
      }
    }

    // ====================================================
    // UI / Exit
    // ====================================================

    int key = -1;

    if (camera) {
      key = cv::waitKey(1);
    }

    if (key == 'q' || key == 27) {
      break;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }

  // ========================================================
  // Shutdown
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

  if (motor) {
    motor->setNormalized(0.0F);
  }

  if (steering) {
    steering->setNormalized(0.0F);
  }

  // ========================================================
  // Flush / Close Log Files
  // ========================================================

  if (steering_log_file.is_open()) {
    steering_log_file.flush();
    steering_log_file.close();
  }

  for (auto &[sensor_id, log_file] : tof_log_files) {
    if (log_file.is_open()) {
      log_file.flush();
      log_file.close();
    }
  }

  if (camera) {
    cv::destroyAllWindows();
  }

  Logger::info("Autonomous application stopped");

  return 0;
}