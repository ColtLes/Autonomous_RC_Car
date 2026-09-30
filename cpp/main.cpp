#include "config.hpp"
#include "utils/logger.hpp"
#include "camera/camera.hpp"
#include "controller/xbox_controller.hpp"
#include "gpio/rc_pwm_output.hpp"
#include "tof_sensor/vl53l1x.hpp"

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include <opencv2/highgui.hpp>

int main()
{
    // ========================================================
    // Camera
    // ========================================================

    camera::Camera camera(
        config::CAMERA_PIPELINE);

    // ========================================================
    // ToF Sensor
    // ========================================================
    tof::Vl53l1x::selectMuxChannel(1);

    tof::Vl53l1x sensor1(
        0x52,
        100);

    sensor1.start();


    tof::Vl53l1x::selectMuxChannel(2);

    tof::Vl53l1x sensor2(
        0x52,
        100);

    sensor2.start();

    // ========================================================
    // Xbox Controller
    // ========================================================

    controller::XboxController controller;


    // ========================================================
    // Steering Servo
    // ========================================================

    gpio::RcPwmOutput steering(
        "/sys/class/pwm/pwmchip0",
        2,      // GPIO18
        1000,
        1500,
        2000);


    // ========================================================
    // Motor ESC
    // ========================================================

    gpio::RcPwmOutput motor(
        "/sys/class/pwm/pwmchip0",
        3,      // GPIO19
        1500,
        1600,
        1750);


    Logger::info("Autonomous application started");


    // ========================================================
    // Main Loop
    // ========================================================

    while (true)
    {
        // ----------------------------------------------------
        // Xbox Controller
        // ----------------------------------------------------

        controller.update();

        Logger::debug(
            "Steering: " +
            std::to_string(controller.leftStickX()) +

            " | LT: " +
            std::to_string(controller.leftTrigger()) +

            " | RT: " +
            std::to_string(controller.rightTrigger()) +

            " | B: " +
            std::to_string(controller.b()) +

            " | A: " +
            std::to_string(controller.a()));

        const float steering_command = controller.leftStickX();
        const float throttle_command = controller.rightTrigger() - controller.leftTrigger();

        steering.setNormalized(steering_command);
        motor.setNormalized(throttle_command);


        // ----------------------------------------------------
        // ToF Sensor
        // ----------------------------------------------------

        tof::Vl53l1x::selectMuxChannel(1);

        if (sensor1.dataReady())
        {
            std::cout
                << "Sensor 1: "
                << sensor1.readDistanceMeters()
                << " m\n";
        }


        tof::Vl53l1x::selectMuxChannel(2);

        if (sensor2.dataReady())
        {
            std::cout
                << "Sensor 2: "
                << sensor2.readDistanceMeters()
                << " m\n";
        }


        // ----------------------------------------------------
        // Camera
        // ----------------------------------------------------

        cv::Mat frame = camera.read();

        if (!frame.empty())
        {
            cv::imshow("RC Car Camera", frame);
        }


        // ----------------------------------------------------
        // UI / Exit
        // ----------------------------------------------------

        // waitKey() is required for OpenCV to update the window.
        
        // Press Q or ESC to quit.
        const int key = cv::waitKey(1);

        if (key == 'q' || key == 27)
        {
            break;
        }


        std::this_thread::sleep_for(
            std::chrono::milliseconds(5));
    }


    // ========================================================
    // Shutdown
    // ========================================================

    tof::Vl53l1x::selectMuxChannel(1);
    sensor1.stop();
    tof::Vl53l1x::selectMuxChannel(2);
    sensor2.stop();

    motor.setNormalized(0.0F);
    steering.setNormalized(0.0F);

    cv::destroyAllWindows();

    Logger::info("Autonomous application stopped");

    return 0;
}