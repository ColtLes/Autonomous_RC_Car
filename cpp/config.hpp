#pragma once

#include <string>

namespace config
{
    enum class LogLevel
    {
        DEBUG,
        INFO,
        WARN,
        ERROR,
        OFF
    };

    inline LogLevel LOG_LEVEL = LogLevel::DEBUG;

    const std::string CAMERA_PIPELINE =
        "libcamerasrc ! "
        "video/x-raw,"
        "colorimetry=bt709,"
        "format=NV12,"
        "width=640,"
        "height=480,"
        "framerate=30/1 ! "
        "queue ! "
        "videoconvert ! "
        "video/x-raw,format=BGR ! "
        "appsink drop=true max-buffers=1 sync=false";

} // namespace config