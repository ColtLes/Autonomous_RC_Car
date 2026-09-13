#pragma once

#include <cstddef>
#include <string>

namespace gpio
{

class RcPwmOutput
{
public:
    RcPwmOutput(
        std::string pwm_chip,
        std::size_t channel,
        int min_pulse_us = 1000,
        int center_pulse_us = 1500,
        int max_pulse_us = 2000,
        int frequency_hz = 50);

    ~RcPwmOutput();

    RcPwmOutput(const RcPwmOutput&) = delete;
    RcPwmOutput& operator=(const RcPwmOutput&) = delete;

    void setNormalized(float value);
    void setPulseWidthUs(int pulse_width_us);

    void neutral();

private:
    void enable();
    void disable();

    static void writeFile(
        const std::string& path,
        const std::string& value);

    std::string m_pwm_chip;
    std::string m_pwm_path;

    std::size_t m_channel;

    int m_min_pulse_us;
    int m_center_pulse_us;
    int m_max_pulse_us;

    int m_period_ns;
};

} // namespace gpio