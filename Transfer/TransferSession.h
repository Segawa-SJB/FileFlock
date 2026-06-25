#pragma once

#include <string>
#include <atomic>

class TransferSession
{
public:
    TransferSession(
        const std::string& source,
        const std::string& destination);

    bool start();
    bool destinationExists() const;

private:
    std::string source_;
    std::string destination_;

    std::atomic<bool> paused_{false};
    std::atomic<bool> cancelled_{false};

    void listenForControls();
    long long getFileSize(const std::string& path) const;
};