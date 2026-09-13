#include "gpio/rc_pwm_output.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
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
        throw std::runtime_error(
            "PWM channel did not appear: " + m_pwm_path);
    }

    // Make sure PWM is disabled before configuring it.
    disable();

    // Set duty to zero before changing the period.
    writeFile(
        m_pwm_path + "/duty_cycle",
        "0");

    writeFile(
        m_pwm_path + "/period",
        std::to_string(m_period_ns));

    // Always initialize an RC output at neutral.
    setPulseWidthUs(m_center_pulse_us);

    enable();
}

RcPwmOutput::~RcPwmOutput()
{
    neutral();
    disable();
}

void RcPwmOutput::setNormalized(float value)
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

    setPulseWidthUs(pulse_width_us);
}

void RcPwmOutput::setPulseWidthUs(int pulse_width_us)
{
    pulse_width_us = std::clamp(
        pulse_width_us,
        m_min_pulse_us,
        m_max_pulse_us);

    const int duty_cycle_ns =
        pulse_width_us * 1000;

    writeFile(
        m_pwm_path + "/duty_cycle",
        std::to_string(duty_cycle_ns));
}

void RcPwmOutput::neutral()
{
    setPulseWidthUs(m_center_pulse_us);
}

void RcPwmOutput::enable()
{
    writeFile(
        m_pwm_path + "/enable",
        "1");
}

void RcPwmOutput::disable()
{
    if (std::filesystem::exists(m_pwm_path + "/enable"))
    {
        writeFile(
            m_pwm_path + "/enable",
            "0");
    }
}

void RcPwmOutput::writeFile(
    const std::string& path,
    const std::string& value)
{
    std::ofstream file(path);

    if (!file)
    {
        throw std::runtime_error(
            "Could not open PWM file: " +
            path +
            " (" +
            std::strerror(errno) +
            ")");
    }

    file << value;

    if (!file)
    {
        throw std::runtime_error(
            "Could not write PWM file: " +
            path +
            " (" +
            std::strerror(errno) +
            ")");
    }
}

} // namespace gpio