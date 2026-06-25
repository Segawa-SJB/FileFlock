#include "Logger.h"

#include <fstream>
#include <ctime>

bool Logger::enabled_ = false;

void Logger::enable(bool value)
{
    enabled_ = value;
}

void Logger::log(const std::string& message)
{
    if (!enabled_)
    {
        return;
    }

    std::ofstream file("fileflock_log.txt", std::ios::app);

    if (!file)
    {
        return;
    }

    std::time_t now = std::time(nullptr);

    file << "-----------------------------\n";
    file << "Time: " << std::ctime(&now);
    file << message << "\n";
}