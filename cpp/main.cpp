#include "config.hpp"
#include "utils/logger.hpp"
#include "camera/camera.hpp"
#include "controller/xbox_controller.hpp"
#include "gpio/rc_pwm_output.hpp"
#include "tof_sensor/vl53l1x.hpp"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include <opencv2/highgui.hpp>


struct TofSensor
{
    int id;
    uint8_t mux_channel;
    std::unique_ptr<tof::Vl53l1x> sensor;
};


int main()
{
    // ========================================================
    // Components
    // ========================================================

    std::unique_ptr<camera::Camera> camera;

    std::unique_ptr<controller::XboxController> controller;

    std::unique_ptr<gpio::RcPwmOutput> steering;
    std::unique_ptr<gpio::RcPwmOutput> motor;

    std::vector<TofSensor> tof_sensors;


    // ========================================================
    // Camera
    // ========================================================

    if (config::ENABLE_CAMERA)
    {
        camera = std::make_unique<camera::Camera>(config::CAMERA_PIPELINE);
        Logger::info("Camera enabled");
    }

    // ========================================================
    // ToF Sensor
    // ========================================================

    for (const int sensor_id :
         config::ENABLED_TOF_SENSORS)
    {
        if (sensor_id < 0 || sensor_id > 6)
        {
            Logger::error("Invalid ToF sensor ID: " + std::to_string(sensor_id));
            continue;
        }

        /*
         * Logical sensor mapping:
         *
         * Sensor 0 -> mux channel 0
         * Sensor 1 -> mux channel 1
         * Sensor 2 -> mux channel 2
         * Sensor 3 -> mux channel 3
         * Sensor 4 -> mux channel 4
         * Sensor 5 -> mux channel 5
         * Sensor 6 -> mux channel 6
         */
        const uint8_t mux_channel = static_cast<uint8_t>(sensor_id);
        tof::Vl53l1x::selectMuxChannel(mux_channel);
        auto sensor = std::make_unique<tof::Vl53l1x>(
                config::TOF_I2C_ADDRESS,
                config::TOF_TIMING_BUDGET_MS
            );

        sensor->start();
        tof_sensors.push_back(
            TofSensor{
                sensor_id,
                mux_channel,
                std::move(sensor)
            });

        Logger::info(
            "ToF sensor " + std::to_string(sensor_id) +
            " enabled on mux channel " + std::to_string(mux_channel));
    }

    // ========================================================
    // Xbox Controller
    // ========================================================

    if (config::ENABLE_CONTROLLER)
    {
        controller = std::make_unique<controller::XboxController>(config::CONTROLLER_DEVICE);
        Logger::info("Xbox controller enabled");
    }


    // ========================================================
    // Steering Servo
    // ========================================================

    if (config::ENABLE_STEERING)
    {
        steering = std::make_unique<gpio::RcPwmOutput>(
                        config::PWM_CHIP,
                        config::STEERING_PWM_CHANNEL,
                        1000,
                        1500,
                        2000);
        Logger::info("Steering enabled");
    }


    // ========================================================
    // Motor ESC
    // ========================================================

    if (config::ENABLE_MOTOR)
    {
        motor = std::make_unique<gpio::RcPwmOutput>(
                    config::PWM_CHIP,
                    config::MOTOR_PWM_CHANNEL,
                    1500,
                    1600,
                    1750);
        Logger::info("Motor enabled");
    }


    Logger::info("Autonomous application started");


    // ========================================================
    // Main Loop
    // ========================================================

    while (true)
    {
        // ====================================================
        // Xbox Controller
        // ====================================================

        if (controller)
        {
            controller->update();

            Logger::debug(
                "Steering: " +
                std::to_string(
                    controller->leftStickX()) +

                " | LT: " +
                std::to_string(
                    controller->leftTrigger()) +

                " | RT: " +
                std::to_string(
                    controller->rightTrigger()) +

                " | B: " +
                std::to_string(
                    controller->b()) +

                " | A: " +
                std::to_string(
                    controller->a()));


            const float steering_command =
                controller->leftStickX();

            const float throttle_command =
                controller->rightTrigger() -
                controller->leftTrigger();


            if (steering)
            {
                steering->setNormalized(
                    steering_command);
            }


            if (motor)
            {
                motor->setNormalized(
                    throttle_command);
            }
        }


        // ====================================================
        // ToF Sensors
        // ====================================================

        for (auto& tof_sensor :
             tof_sensors)
        {
            tof::Vl53l1x::selectMuxChannel(tof_sensor.mux_channel);

            if (tof_sensor.sensor->dataReady())
            {
                std::cout << "Sensor " << tof_sensor.id
                    << ": " << tof_sensor.sensor->readDistanceMeters() << " m\n";
            }
        }


        // ====================================================
        // Camera
        // ====================================================

        if (camera)
        {
            cv::Mat frame = camera->read();

            if (!frame.empty())
            {
                cv::imshow("RC Car Camera", frame);
            }
        }


        // ====================================================
        // UI / Exit
        // ====================================================

        int key = -1;
        if (camera)
        {
            key = cv::waitKey(1);
        }

        if (key == 'q' || key == 27)
        {
            break;
        }


        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }


    // ========================================================
    // Shutdown
    // ========================================================

    for (auto& tof_sensor : tof_sensors)
    {
        tof::Vl53l1x::selectMuxChannel(tof_sensor.mux_channel);
        tof_sensor.sensor->stop();
    }


    if (motor)
    {
        motor->setNormalized(0.0F);
    }


    if (steering)
    {
        steering->setNormalized(0.0F);
    }


    if (camera)
    {
        cv::destroyAllWindows();
    }


    Logger::info("Autonomous application stopped");
    return 0;
}