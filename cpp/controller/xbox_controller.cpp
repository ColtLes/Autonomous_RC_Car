#include "controller/xbox_controller.hpp"
#include "utils/logger.hpp"

#include <cerrno>
#include <fcntl.h>
#include <linux/joystick.h>
#include <unistd.h>

namespace controller
{

XboxController::XboxController(const std::string& device)
{
    m_fd = open(device.c_str(), O_RDONLY | O_NONBLOCK);

    if (m_fd < 0)
    {
        Logger::error(
            "Could not open Xbox controller: " + device);
    }
}

XboxController::~XboxController()
{
    if (m_fd >= 0)
    {
        close(m_fd);
    }
}

bool XboxController::isConnected() const
{
    return m_fd >= 0;
}

bool XboxController::update()
{
    if (m_fd < 0)
    {
        Logger::debug("No new input from controller.");
        return false;
    }

    js_event event{};

    ssize_t bytes_read;
    while ((bytes_read = read(m_fd, &event, sizeof(event))) == sizeof(event))
    {
        // Remove JS_EVENT_INIT flag if present.
        const std::uint8_t type =
            event.type & ~JS_EVENT_INIT;

        if (type == JS_EVENT_AXIS)
        {
            if (event.number < m_axes.size())
            {
                m_axes[event.number] = event.value;
            }
        }
        else if (type == JS_EVENT_BUTTON)
        {
            if (event.number < m_buttons.size())
            {
                m_buttons[event.number] =
                    event.value != 0;
            }
        }
    }

    if (bytes_read < 0 && errno != EAGAIN && errno != EWOULDBLOCK)
    {
        Logger::error("Failed to read Xbox controller input.");
        return false;
    }

    return true;
}

float XboxController::normalizeAxis(std::int16_t value)
{
    constexpr float MAX_AXIS = 32767.0F;

    return static_cast<float>(value) / MAX_AXIS;
}

float XboxController::normalizeTrigger(std::int16_t value)
{
    constexpr float MAX_AXIS = 32767.0F;

    // Trigger raw range:
    // -32767 -> not pressed
    // +32767 -> fully pressed
    return (
        static_cast<float>(value) + MAX_AXIS
    ) / (2.0F * MAX_AXIS);
}

float XboxController::leftStickX() const
{
    return normalizeAxis(-1 * m_axes[static_cast<std::size_t>(XboxAxis::LEFT_STICK_X)]);
}

float XboxController::leftStickY() const
{
    return normalizeAxis(m_axes[static_cast<std::size_t>(XboxAxis::LEFT_STICK_Y)]);
}

float XboxController::leftTrigger() const
{
    return normalizeTrigger(m_axes[static_cast<std::size_t>(XboxAxis::LEFT_TRIGGER)]);
}

float XboxController::rightStickX() const
{
    return normalizeAxis(m_axes[static_cast<std::size_t>(XboxAxis::RIGHT_STICK_X)]);
}

float XboxController::rightStickY() const
{
    return normalizeAxis(m_axes[static_cast<std::size_t>(XboxAxis::RIGHT_STICK_Y)]);
}

float XboxController::rightTrigger() const
{
    return normalizeTrigger(m_axes[static_cast<std::size_t>(XboxAxis::RIGHT_TRIGGER)]);
}

bool XboxController::a() const
{
    return m_buttons[static_cast<std::size_t>(XboxButton::A)];
}

bool XboxController::b() const
{
    return m_buttons[static_cast<std::size_t>(XboxButton::B)];
}

bool XboxController::x() const
{
    return m_buttons[static_cast<std::size_t>(XboxButton::X)];
}

bool XboxController::y() const
{
    return m_buttons[static_cast<std::size_t>(XboxButton::Y)];
}

} // namespace controller