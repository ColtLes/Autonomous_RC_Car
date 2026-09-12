#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace controller
{

    enum class XboxAxis : std::uint8_t
    {
        LEFT_STICK_X = 0,
        LEFT_STICK_Y = 1,
        RIGHT_STICK_X = 2,
        RIGHT_STICK_Y = 3,
        RIGHT_TRIGGER = 4,
        LEFT_TRIGGER = 5
    };

    enum class XboxButton : std::uint8_t
    {
        A = 0,
        B = 1,
        X = 2,
        Y = 3
    };

    class XboxController
    {
    public:
        explicit XboxController(const std::string& device = "/dev/input/js0");
        ~XboxController();

        XboxController(const XboxController&) = delete;
        XboxController& operator=(const XboxController&) = delete;

        bool isConnected() const;

        void update();

        float leftStickX() const;
        float leftStickY() const;

        float rightStickX() const;
        float rightStickY() const;

        float leftTrigger() const;
        float rightTrigger() const;

        bool a() const;
        bool b() const;
        bool x() const;
        bool y() const;

    private:
        static float normalizeAxis(std::int16_t value);
        static float normalizeTrigger(std::int16_t value);

        int m_fd = -1;

        std::array<std::int16_t, 8> m_axes{};
        std::array<bool, 11> m_buttons{};
    };
}
