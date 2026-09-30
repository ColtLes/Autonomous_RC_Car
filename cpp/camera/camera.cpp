#include "camera/camera.hpp"
#include "utils/logger.hpp"
namespace camera
{

Camera::Camera(const std::string& camera_pipeline)
    : m_camera_pipeline(camera_pipeline)
{
    start();
}

Camera::~Camera()
{
    stop();
}

bool Camera::start()
{
    if (m_video_capture.isOpened())
    {
        Logger::debug("Camera already open.");
        return true;
    }

    Logger::info("Starting camera.");

    if (!m_video_capture.open(m_camera_pipeline, cv::CAP_GSTREAMER))
    {
        Logger::error("Failed to open camera.");
        return false;
    }

    Logger::info("Camera started.");
    return true;
}

bool Camera::stop()
{
    if (!m_video_capture.isOpened())
    {
        Logger::debug("Camera already stopped.");
        return true;
    }

    Logger::info("Stopping camera.");

    m_video_capture.release();

    Logger::info("Camera stopped.");
    return true;
}

cv::Mat Camera::read()
{
    cv::Mat frame;

    if (!m_video_capture.isOpened())
    {
        Logger::error("Cannot read frame because camera is not open.");
        return frame;
    }

    Logger::debug("Reading frame from camera.");
    if (!m_video_capture.read(frame) || frame.empty())
    {
        Logger::error("Failed to read frame from camera.");
        return cv::Mat{};
    }

    Logger::debug("Successfully read frame from camera.");
    return frame;
}

}
