#include <opencv2/opencv.hpp>
#include <string>

namespace camera {

class Camera {
private:
  std::string m_camera_pipeline;
  cv::VideoCapture m_video_capture;

public:
  /// @brief Constructs a new Camera object with the default camera pipeline.
  Camera(const std::string &camera_pipeline = "");

  ~Camera();

  bool start();

  bool stop();

  cv::Mat read();
};

} // namespace camera