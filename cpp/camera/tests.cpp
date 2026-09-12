#include <gtest/gtest.h>

#include <opencv2/opencv.hpp>

#include "config.hpp"
#include "camera/camera.hpp"

TEST(CameraTests, ConstructorOpensCamera)
{
    Camera camera(config::CAMERA_PIPELINE);

    cv::Mat frame = camera.read();

    ASSERT_FALSE(frame.empty())
        << "Failed to capture a frame using the Camera class";

    EXPECT_EQ(frame.cols, 640);
    EXPECT_EQ(frame.rows, 480);
    EXPECT_EQ(frame.channels(), 3);
}

TEST(CameraTests, DestructorReleasesCamera)
{
    {
        Camera camera(config::CAMERA_PIPELINE);
        cv::Mat frame = camera.read();
        ASSERT_FALSE(frame.empty())
            << "Failed to capture a frame using the Camera class";
    } // Camera goes out of scope here

    // After the camera object is destroyed, we should be able to create a new one
    EXPECT_NO_THROW({
        Camera new_camera(config::CAMERA_PIPELINE);
        cv::Mat new_frame = new_camera.read();
        ASSERT_FALSE(new_frame.empty())
            << "Failed to capture a frame using the new Camera object after destruction of the previous one";
    });
}

TEST (CameraTests, StopReleasesCamera)
{
    Camera camera(config::CAMERA_PIPELINE);

    camera.stop();

    cv::Mat frame = camera.read();

    ASSERT_TRUE(frame.empty())
        << "Camera should not capture frames after stop() is called";
}

TEST (CameraTests, StopWithoutStartDoesNotCrash)
{
    Camera camera(config::CAMERA_PIPELINE);

    // Call stop without starting the camera
    camera.stop();

    // Ensure that calling stop again does not crash
    EXPECT_NO_THROW(camera.stop());
}

TEST (CameraTests, ReadWithoutStartReturnsEmptyFrame)
{
    Camera camera(config::CAMERA_PIPELINE);
    camera.stop(); // Ensure the camera is stopped

    // Call read without starting the camera
    cv::Mat frame = camera.read();

    ASSERT_TRUE(frame.empty())
        << "Camera should return an empty frame when read() is called without start()";
}

TEST (CameraTests, InvalidPipelineThrowsException)
{
    const std::string invalid_pipeline = "invalid_pipeline_string";

    EXPECT_THROW({
        Camera camera(invalid_pipeline);
    }, std::runtime_error);
}

TEST (CameraTests, ReadAfterStopReturnsEmptyFrame)
{
    Camera camera(config::CAMERA_PIPELINE);

    // Capture a frame before stopping
    cv::Mat frame_before_stop = camera.read();
    ASSERT_FALSE(frame_before_stop.empty())
        << "Failed to capture a frame before stopping the camera";

    // Stop the camera
    camera.stop();

    // Attempt to read after stopping
    cv::Mat frame_after_stop = camera.read();
    ASSERT_TRUE(frame_after_stop.empty())
        << "Camera should return an empty frame after stop() is called";
}

TEST (CameraTests, StartAfterStopAllowsCapture)
{
    Camera camera(config::CAMERA_PIPELINE);

    // Capture a frame before stopping
    cv::Mat frame_before_stop = camera.read();
    ASSERT_FALSE(frame_before_stop.empty())
        << "Failed to capture a frame before stopping the camera";

    // Stop the camera
    camera.stop();

    // Start the camera again
    camera.start();

    // Capture a frame after restarting
    cv::Mat frame_after_restart = camera.read();
    ASSERT_FALSE(frame_after_restart.empty())
        << "Failed to capture a frame after restarting the camera";
}