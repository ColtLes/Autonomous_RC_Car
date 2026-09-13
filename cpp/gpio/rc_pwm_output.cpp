#include "gpio/rc_pwm_output.hpp"
#include "utils/logger.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <thread>
#include <cerrno>
#include <cstring>

namespace gpio
{

RcPwmOutput::RcPwmOutput(
    std::string pwm_chip,
    std::size_t channel,
    int min_pulse_us,
    int center_pulse_us,
    int max_pulse_us,
    int frequency_hz)
    : m_pwm_chip(std::move(pwm_chip)),
      m_channel(channel),
      m_min_pulse_us(min_pulse_us),
      m_center_pulse_us(center_pulse_us),
      m_max_pulse_us(max_pulse_us),
      m_period_ns(1'000'000'000 / frequency_hz)
{
    m_pwm_path =
        m_pwm_chip + "/pwm" + std::to_string(m_channel);

    if (!std::filesystem::exists(m_pwm_path))
    {
        writeFile(
            m_pwm_chip + "/export",
            std::to_string(m_channel));

        for (int i = 0; i < 100; ++i)
        {
            if (std::filesystem::exists(m_pwm_path))
            {
                break;
            }

            std::this_thread::sleep_for(
                std::chrono::milliseconds(10));
        }
    }

    if (!std::filesystem::exists(m_pwm_path))
    {
        Logger::error(
            "PWM channel did not appear: " + m_pwm_path);
        return;
    }

    // Make sure PWM is disabled before configuring it.
    disable();

    // Set duty to zero before changing the period.
    if (!writeFile(
            m_pwm_path + "/duty_cycle",
            "0") ||
        !writeFile(
            m_pwm_path + "/period",
            std::to_string(m_period_ns)) ||
        !setPulseWidthUs(m_center_pulse_us) ||
        !enable())
    {
        Logger::error("Failed to initialize PWM channel: " + m_pwm_path);
    }
}

RcPwmOutput::~RcPwmOutput()
{
    neutral();
    disable();
}

bool RcPwmOutput::setNormalized(float value)
{
    value = std::clamp(value, -1.0F, 1.0F);

    int pulse_width_us;

    if (value >= 0.0F)
    {
        pulse_width_us =
            m_center_pulse_us +
            static_cast<int>(
                value *
                (m_max_pulse_us - m_center_pulse_us));
    }
    else
    {
        pulse_width_us =
            m_center_pulse_us +
            static_cast<int>(
                value *
                (m_center_pulse_us - m_min_pulse_us));
    }

    return setPulseWidthUs(pulse_width_us);
}

bool RcPwmOutput::setPulseWidthUs(int pulse_width_us)
{
    pulse_width_us = std::clamp(
        pulse_width_us,
        m_min_pulse_us,
        m_max_pulse_us);

    const int duty_cycle_ns =
        pulse_width_us * 1000;

    return writeFile(
        m_pwm_path + "/duty_cycle",
        std::to_string(duty_cycle_ns));
}

bool RcPwmOutput::neutral()
{
    return setPulseWidthUs(m_center_pulse_us);
}

bool RcPwmOutput::enable()
{
    return writeFile(
        m_pwm_path + "/enable",
        "1");
}

bool RcPwmOutput::disable()
{
    if (std::filesystem::exists(m_pwm_path + "/enable"))
    {
        return writeFile(
            m_pwm_path + "/enable",
            "0");
    }

    return true;
}

bool RcPwmOutput::writeFile(
    const std::string& path,
    const std::string& value)
{
    std::ofstream file(path);

    if (!file)
    {
        Logger::error(
            "Could not open PWM file: " +
            path +
            " (" +
            std::strerror(errno) +
            ")");
        return false;
    }

    file << value;

    if (!file)
    {
        Logger::error(
            "Could not write PWM file: " +
            path +
            " (" +
            std::strerror(errno) +
            ")");
            return false;
    }

    return true;
}

} // namespace gpio