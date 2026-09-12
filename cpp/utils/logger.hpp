#pragma once

#include <iostream>
#include <string>

#include "config.hpp"

class Logger
{
public:
    static void debug(const std::string& message)
    {
        log(config::LogLevel::DEBUG, "DEBUG", message);
    }

    static void info(const std::string& message)
    {
        log(config::LogLevel::INFO, "INFO", message);
    }

    static void warn(const std::string& message)
    {
        log(config::LogLevel::WARN, "WARN", message);
    }

    static void error(const std::string& message)
    {
        log(config::LogLevel::ERROR, "ERROR", message);
    }

private:
    static void log(
        config::LogLevel level,
        const std::string& level_name,
        const std::string& message)
    {
        if (level < config::LOG_LEVEL || config::LOG_LEVEL == config::LogLevel::OFF)
        {
            return;
        }

        std::ostream& output =
            level >= config::LogLevel::WARN ? std::cerr : std::cout;

        output << "[" << level_name << "] " << message << std::endl;
    }
};