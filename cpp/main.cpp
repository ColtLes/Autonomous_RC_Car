#include "config.hpp"
#include "utils/logger.hpp"
#include "camera/camera.hpp"
#include "controller/xbox_controller.hpp"
#include "gpio/rc_pwm_output.hpp"
#include "tof_sensor/vl53l1x.hpp"

#include <chrono>
#include <thread>

int main()
{
    tof::Vl53l1x sensor(
        0x52,
        100);   // 100 ms timing budget

    sensor.start();

    // controller::XboxController controller;

    // gpio::RcPwmOutput steering(
    //     "/sys/class/pwm/pwmchip0",
    //     2,      // GPIO18
    //     1000,
    //     1500,
    //     2000);

    // gpio::RcPwmOutput motor(
    //     "/sys/class/pwm/pwmchip0",
    //     3,
    //     1500,
    //     1600,
    //     1750);

    while (true)
    {
        // controller.update();

        // Logger::debug(
        //     "Steering: " + std::to_string(controller.leftStickX()) +
        //     " | LT: " + std::to_string(controller.leftTrigger()) +
        //     " | RT: " + std::to_string(controller.rightTrigger()) +
        //     " | B: " + std::to_string(controller.b()) +
        //     " | A: " + std::to_string(controller.a()));

        // const float steering_command =
        //     controller.leftStickX();

        // const float throttle_command =
        //     controller.rightTrigger() -
        //     controller.leftTrigger();

        // steering.setNormalized(steering_command);
        // motor.setNormalized(throttle_command);

        if (sensor.dataReady())
        {
            std::cout
                << "Distance: "
                << sensor.readDistanceMeters()
                << " m\n";
        }

        std::this_thread::sleep_for(
            std::chrono::milliseconds(5));
}

    return 0;
}
