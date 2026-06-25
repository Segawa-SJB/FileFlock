#pragma once

#include <string>

class Logger
{
public:
    static void enable(bool value);
    static void log(const std::string& message);

private:
    static bool enabled_;
};