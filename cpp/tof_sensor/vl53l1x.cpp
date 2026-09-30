#include "tof_sensor/vl53l1x.hpp"

#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <thread>
#include <vector>

#include <fcntl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <unistd.h>


// ============================================================
// Linux platform implementation required by ST VL53L1X ULD
// ============================================================

namespace
{

constexpr const char* I2C_DEVICE = "/dev/i2c-1";

/*
 * ST ULD:
 *     0x52
 *
 * Linux 7-bit I2C address:
 *     0x29
 *
 * 0x52 >> 1 = 0x29
 */
uint16_t toLinuxI2cAddress(uint16_t dev)
{
    return dev >> 1;
}

int openI2cBus()
{
    return ::open(I2C_DEVICE, O_RDWR);
}

} // namespace


extern "C"
{

int8_t VL53L1_WriteMulti(
    uint16_t dev,
    uint16_t index,
    uint8_t* pdata,
    uint32_t count)
{
    if (pdata == nullptr && count != 0)
    {
        return -1;
    }

    const int fd = openI2cBus();

    if (fd < 0)
    {
        return -1;
    }

    /*
     * Two bytes for the 16-bit VL53L1X register address,
     * followed by the payload.
     */
    std::vector<uint8_t> buffer(count + 2);

    buffer[0] =
        static_cast<uint8_t>((index >> 8) & 0xFF);

    buffer[1] =
        static_cast<uint8_t>(index & 0xFF);

    for (uint32_t i = 0; i < count; ++i)
    {
        buffer[i + 2] = pdata[i];
    }

    i2c_msg message{};

    message.addr =
        static_cast<__u16>(
            toLinuxI2cAddress(dev));

    message.flags = 0;

    message.len =
        static_cast<__u16>(
            buffer.size());

    message.buf =
        buffer.data();

    i2c_rdwr_ioctl_data transaction{};

    transaction.msgs = &message;
    transaction.nmsgs = 1;

    const int result =
        ::ioctl(
            fd,
            I2C_RDWR,
            &transaction);

    ::close(fd);

    if (result < 0)
    {
        return -1;
    }

    return 0;
}


int8_t VL53L1_ReadMulti(
    uint16_t dev,
    uint16_t index,
    uint8_t* pdata,
    uint32_t count)
{
    if (pdata == nullptr || count == 0)
    {
        return -1;
    }

    const int fd = openI2cBus();

    if (fd < 0)
    {
        return -1;
    }

    /*
     * VL53L1X register addresses are 16-bit.
     */
    uint8_t register_address[2] =
    {
        static_cast<uint8_t>((index >> 8) & 0xFF),
        static_cast<uint8_t>(index & 0xFF)
    };

    /*
     * Message 1:
     * Tell the VL53L1X which register we want.
     *
     * Message 2:
     * Read the requested bytes.
     *
     * I2C_RDWR performs this as one combined transaction with
     * a repeated START between the write and read.
     */
    i2c_msg messages[2]{};

    messages[0].addr =
        static_cast<__u16>(
            toLinuxI2cAddress(dev));

    messages[0].flags = 0;
    messages[0].len = 2;
    messages[0].buf = register_address;


    messages[1].addr =
        static_cast<__u16>(
            toLinuxI2cAddress(dev));

    messages[1].flags = I2C_M_RD;

    messages[1].len =
        static_cast<__u16>(count);

    messages[1].buf = pdata;


    i2c_rdwr_ioctl_data transaction{};

    transaction.msgs = messages;
    transaction.nmsgs = 2;

    const int result =
        ::ioctl(
            fd,
            I2C_RDWR,
            &transaction);

    ::close(fd);

    if (result < 0)
    {
        return -1;
    }

    return 0;
}


int8_t VL53L1_WrByte(
    uint16_t dev,
    uint16_t index,
    uint8_t data)
{
    return VL53L1_WriteMulti(
        dev,
        index,
        &data,
        1);
}


int8_t VL53L1_WrWord(
    uint16_t dev,
    uint16_t index,
    uint16_t data)
{
    uint8_t buffer[2] =
    {
        static_cast<uint8_t>((data >> 8) & 0xFF),
        static_cast<uint8_t>(data & 0xFF)
    };

    return VL53L1_WriteMulti(
        dev,
        index,
        buffer,
        2);
}


int8_t VL53L1_WrDWord(
    uint16_t dev,
    uint16_t index,
    uint32_t data)
{
    uint8_t buffer[4] =
    {
        static_cast<uint8_t>((data >> 24) & 0xFF),
        static_cast<uint8_t>((data >> 16) & 0xFF),
        static_cast<uint8_t>((data >> 8) & 0xFF),
        static_cast<uint8_t>(data & 0xFF)
    };

    return VL53L1_WriteMulti(
        dev,
        index,
        buffer,
        4);
}


int8_t VL53L1_RdByte(
    uint16_t dev,
    uint16_t index,
    uint8_t* data)
{
    return VL53L1_ReadMulti(
        dev,
        index,
        data,
        1);
}


int8_t VL53L1_RdWord(
    uint16_t dev,
    uint16_t index,
    uint16_t* data)
{
    if (data == nullptr)
    {
        return -1;
    }

    uint8_t buffer[2]{};

    const int8_t status =
        VL53L1_ReadMulti(
            dev,
            index,
            buffer,
            2);

    if (status != 0)
    {
        return status;
    }

    *data =
        (static_cast<uint16_t>(buffer[0]) << 8) |
        static_cast<uint16_t>(buffer[1]);

    return 0;
}


int8_t VL53L1_RdDWord(
    uint16_t dev,
    uint16_t index,
    uint32_t* data)
{
    if (data == nullptr)
    {
        return -1;
    }

    uint8_t buffer[4]{};

    const int8_t status =
        VL53L1_ReadMulti(
            dev,
            index,
            buffer,
            4);

    if (status != 0)
    {
        return status;
    }

    *data =
        (static_cast<uint32_t>(buffer[0]) << 24) |
        (static_cast<uint32_t>(buffer[1]) << 16) |
        (static_cast<uint32_t>(buffer[2]) << 8) |
        static_cast<uint32_t>(buffer[3]);

    return 0;
}


int8_t VL53L1_WaitMs(
    uint16_t dev,
    int32_t wait_ms)
{
    (void)dev;

    if (wait_ms < 0)
    {
        return -1;
    }

    std::this_thread::sleep_for(
        std::chrono::milliseconds(wait_ms));

    return 0;
}

} // extern "C"


// ============================================================
// C++ VL53L1X wrapper
// ============================================================

namespace tof
{


void Vl53l1x::selectMuxChannel(
    uint8_t channel,
    uint8_t mux_address)
{
    if (channel > 7)
    {
        throw std::runtime_error(
            "Invalid TCA9548A channel: " +
            std::to_string(channel));
    }

    const int fd =
        ::open(
            I2C_DEVICE,
            O_RDWR);

    if (fd < 0)
    {
        throw std::runtime_error(
            "Failed to open /dev/i2c-1");
    }

    /*
     * Select the TCA9548A itself.
     *
     * Linux expects its normal 7-bit address,
     * normally 0x70.
     */
    if (::ioctl(
            fd,
            I2C_SLAVE,
            mux_address) < 0)
    {
        ::close(fd);

        throw std::runtime_error(
            "Failed to access TCA9548A at 0x" +
            std::to_string(mux_address));
    }

    /*
     * TCA9548A channel masks:
     *
     * channel 0 -> 00000001 -> 0x01
     * channel 1 -> 00000010 -> 0x02
     * channel 2 -> 00000100 -> 0x04
     * ...
     * channel 7 -> 10000000 -> 0x80
     */
    const uint8_t channel_mask =
        static_cast<uint8_t>(
            1U << channel);

    const ssize_t bytes_written =
        ::write(
            fd,
            &channel_mask,
            1);

    ::close(fd);

    if (bytes_written != 1)
    {
        throw std::runtime_error(
            "Failed to select TCA9548A channel " +
            std::to_string(channel));
    }
}


Vl53l1x::Vl53l1x(
    uint16_t i2c_address,
    uint16_t timing_budget_ms)
    : i2c_address_(i2c_address),
      timing_budget_ms_(timing_budget_ms)
{
    initialize();
}


Vl53l1x::~Vl53l1x()
{
    if (ranging_)
    {
        // Never throw from destructor.
        VL53L1X_StopRanging(i2c_address_);
    }
}


void Vl53l1x::initialize()
{
    uint8_t booted = 0;

    while (!booted)
    {
        checkStatus(
            VL53L1X_BootState(
                i2c_address_,
                &booted),
            "VL53L1X_BootState");

        if (!booted)
        {
            std::this_thread::sleep_for(
                std::chrono::milliseconds(2));
        }
    }

    checkStatus(
        VL53L1X_SensorInit(
            i2c_address_),
        "VL53L1X_SensorInit");

    // 1 = short range
    // 2 = long range
    checkStatus(
        VL53L1X_SetDistanceMode(
            i2c_address_,
            2),
        "VL53L1X_SetDistanceMode");

    checkStatus(
        VL53L1X_SetTimingBudgetInMs(
            i2c_address_,
            timing_budget_ms_),
        "VL53L1X_SetTimingBudgetInMs");
}


void Vl53l1x::start()
{
    if (ranging_)
    {
        return;
    }

    checkStatus(
        VL53L1X_StartRanging(
            i2c_address_),
        "VL53L1X_StartRanging");

    ranging_ = true;
}


void Vl53l1x::stop()
{
    if (!ranging_)
    {
        return;
    }

    checkStatus(
        VL53L1X_StopRanging(
            i2c_address_),
        "VL53L1X_StopRanging");

    ranging_ = false;
}


bool Vl53l1x::dataReady() const
{
    uint8_t ready = 0;

    checkStatus(
        VL53L1X_CheckForDataReady(
            i2c_address_,
            &ready),
        "VL53L1X_CheckForDataReady");

    return ready != 0;
}


uint16_t Vl53l1x::readDistanceMm()
{
    VL53L1X_Result_t result{};

    checkStatus(
        VL53L1X_GetResult(
            i2c_address_,
            &result),
        "VL53L1X_GetResult");

    checkStatus(
        VL53L1X_ClearInterrupt(
            i2c_address_),
        "VL53L1X_ClearInterrupt");

    return result.Distance;
}


float Vl53l1x::readDistanceMeters()
{
    return static_cast<float>(
        readDistanceMm()) / 1000.0F;
}


void Vl53l1x::checkStatus(
    int status,
    const std::string& operation) const
{
    if (status != 0)
    {
        throw std::runtime_error(
            operation +
            " failed with status " +
            std::to_string(status));
    }
}

} // namespace tof