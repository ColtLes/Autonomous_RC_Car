#include <gtest/gtest.h>

#include "config.hpp"
#include "logger.hpp"

class LoggerTests : public testing::Test {
protected:
  void SetUp() override { m_original_log_level = config::LOG_LEVEL; }

  void TearDown() override { config::LOG_LEVEL = m_original_log_level; }

private:
  config::LogLevel m_original_log_level;
};

TEST_F(LoggerTests, InfoWritesToStdout) {
  testing::internal::CaptureStdout();

  Logger::info("info message");

  EXPECT_EQ(testing::internal::GetCapturedStdout(), "[INFO] info message\n");
}

TEST_F(LoggerTests, WarnWritesToStderr) {
  testing::internal::CaptureStderr();

  Logger::warn("warning message");

  EXPECT_EQ(testing::internal::GetCapturedStderr(), "[WARN] warning message\n");
}

TEST_F(LoggerTests, ErrorWritesToStderr) {
  testing::internal::CaptureStderr();

  Logger::error("error message");

  EXPECT_EQ(testing::internal::GetCapturedStderr(), "[ERROR] error message\n");
}

TEST_F(LoggerTests, DebugIsSuppressedAtInfoLevel) {
  testing::internal::CaptureStdout();
  testing::internal::CaptureStderr();

  Logger::debug("debug message");

  EXPECT_TRUE(testing::internal::GetCapturedStdout().empty());
  EXPECT_TRUE(testing::internal::GetCapturedStderr().empty());
}

TEST_F(LoggerTests, EachLevelEnablesMessagesAtOrAboveThreshold) {
  const std::vector<std::pair<config::LogLevel, std::string>> levels = {
      {config::LogLevel::DEBUG, "[DEBUG] debug\n"},
      {config::LogLevel::INFO, "[INFO] info\n"},
      {config::LogLevel::WARN, "[WARN] warn\n"},
      {config::LogLevel::ERROR, "[ERROR] error\n"},
  };

  for (const auto &[level, expected_message] : levels) {
    config::LOG_LEVEL = level;
    testing::internal::CaptureStdout();
    testing::internal::CaptureStderr();

    Logger::debug("debug");
    Logger::info("info");
    Logger::warn("warn");
    Logger::error("error");

    const std::string output = testing::internal::GetCapturedStdout() +
                               testing::internal::GetCapturedStderr();
    EXPECT_EQ(output, expected_message);
  }
}

TEST_F(LoggerTests, OffSuppressesAllMessages) {
  config::LOG_LEVEL = config::LogLevel::OFF;
  testing::internal::CaptureStdout();
  testing::internal::CaptureStderr();

  Logger::debug("debug");
  Logger::info("info");
  Logger::warn("warn");
  Logger::error("error");

  EXPECT_TRUE(testing::internal::GetCapturedStdout().empty());
  EXPECT_TRUE(testing::internal::GetCapturedStderr().empty());
}
