#include "utils/logger.hpp"
#include "camera/camera.hpp"
#include "controller/xbox_controller.hpp"

#include <chrono>
#include <iostream>
#include <thread>

int main()
{
    controller::XboxController controller;

    while (true)
    {
        controller.update();

        std::cout
            << "Steering: " << controller.leftStickX()
            << " | LT: " << controller.leftTrigger()
            << " | RT: " << controller.rightTrigger()
            << " | B: " << controller.b()
            << " | A: " << controller.a()
            << '\r'
            << std::flush;

        std::this_thread::sleep_for(
            std::chrono::milliseconds(10));
    }

    return 0;
}