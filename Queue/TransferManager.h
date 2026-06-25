#pragma once

#include <string>
#include <vector>

struct TransferJob
{
    std::string source;
    std::string destination;
};

class TransferManager
{
public:
    void addJob(
        const std::string& source,
        const std::string& destination);

    void execute();

private:
    std::vector<TransferJob> jobs_;

    int jobsCompleted_ = 0;
    int jobsSkipped_ = 0;
    int filesCopied_ = 0;

    bool copyFolder(
        const std::string& source,
        const std::string& destination);

    void printSessionSummary();
};