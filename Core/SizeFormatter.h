#pragma once

#include <string>
#include <sstream>
#include <iomanip>

inline std::string formatBytes(long long bytes)
{
    const double KB = 1024.0;
    const double MB = KB * 1024.0;
    const double GB = MB * 1024.0;

    std::stringstream ss;

    if (bytes < KB)
    {
        ss << bytes << " B";
    }
    else if (bytes < MB)
    {
        ss << std::fixed
           << std::setprecision(2)
           << bytes / KB
           << " KB";
    }
    else if (bytes < GB)
    {
        ss << std::fixed
           << std::setprecision(2)
           << bytes / MB
           << " MB";
    }
    else
    {
        ss << std::fixed
           << std::setprecision(2)
           << bytes / GB
           << " GB";
    }

    return ss.str();
}