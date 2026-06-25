#include "TransferManager.h"
#include "../Transfer/TransferSession.h"
#include "../Logging/Logger.h"
#include "../Verification/Verifier.h"

#include <iostream>
#include <filesystem>
#include <chrono>
#include <iomanip>

namespace fs = std::filesystem;

void TransferManager::addJob(
    const std::string& source,
    const std::string& destination)
{
    jobs_.push_back({source, destination});
}

bool confirmOverwrite(const std::string& destination)
{
    if (!fs::exists(destination))
    {
        return true;
    }

    char choice;

    std::cout << "\nDestination already exists:\n";
    std::cout << destination << "\n";
    std::cout << "Overwrite? (y/n): ";

    std::cin >> choice;
    std::cin.ignore();

    return choice == 'y' || choice == 'Y';
}

void TransferManager::execute()
{
    auto sessionStart = std::chrono::steady_clock::now();

    std::cout << "\nExecuting "
              << jobs_.size()
              << " transfer jobs...\n";

    for (auto& job : jobs_)
    {
        std::cout << "\n----------------------------------\n";
        std::cout << "Source: " << job.source << "\n";

        if (fs::is_directory(job.source))
        {
            std::cout << "Type: Folder\n";

            if (copyFolder(job.source, job.destination))
            {
                jobsCompleted_++;
            }
            else
            {
                jobsSkipped_++;
            }
        }
        else
        {
            std::cout << "Type: File\n";

            std::string finalDestination = job.destination;

			if (fs::is_directory(job.destination))
			{
			    finalDestination =
			        (fs::path(job.destination) /
			         fs::path(job.source).filename()).string();
			}
			
			if (fs::equivalent(job.source, finalDestination))
			{
			    std::cout << "\nERROR: Source and destination are the same file. Skipping.\n";
			    jobsSkipped_++;
			    continue;
			}
			
			bool destinationIsPartial = false;

			if (fs::exists(finalDestination))
			{
			    long long sourceSize =
			        static_cast<long long>(fs::file_size(job.source));
			
			    long long destinationSize =
			        static_cast<long long>(fs::file_size(finalDestination));
			
			    if (destinationSize > 0 && destinationSize < sourceSize)
			    {
			        destinationIsPartial = true;
			    }
			}
			
			if (!destinationIsPartial)
			{
			    if (!confirmOverwrite(finalDestination))
			    {
			        std::cout << "Skipped.\n";
			        jobsSkipped_++;
			        continue;
			    }
			}
			
			TransferSession session(job.source, finalDestination);

            if (session.start())
			{
			    jobsCompleted_++;
			    filesCopied_++;
			
			    Logger::log(
				    "SUCCESS: Copied file\nFrom: " +
				    job.source +
				    "\nTo: " +
				    finalDestination +
				    "\nVerification: SHA-256 PASSED");
			}
            else
            {
                jobsSkipped_++;
            }
        }
    }

    auto sessionEnd = std::chrono::steady_clock::now();
    std::chrono::duration<double> elapsed = sessionEnd - sessionStart;

    printSessionSummary();

    std::cout << "Total session time: "
              << std::fixed
              << std::setprecision(2)
              << elapsed.count()
              << " seconds\n";
}

bool TransferManager::copyFolder(
    const std::string& source,
    const std::string& destination)
{
    try
    {
        fs::path sourcePathAbs = fs::absolute(source);
		fs::path destinationPathAbs = fs::absolute(destination);
		
		std::string sourceStr = sourcePathAbs.string();
		std::string destinationStr = destinationPathAbs.string();
		
		if (destinationStr.rfind(sourceStr, 0) == 0)
		{
		    std::cout << "\nERROR: Destination cannot be inside the source folder.\n";
		    std::cout << "This prevents recursive folder copying.\n";
		    return false;
		}
		
		fs::create_directories(destination);

        for (const auto& entry :
             fs::recursive_directory_iterator(source))
        {
            const auto& sourcePath = entry.path();

            auto relativePath =
                fs::relative(sourcePath, source);

            auto destinationPath =
                fs::path(destination) / relativePath;

            if (entry.is_directory())
            {
                fs::create_directories(destinationPath);
            }
            else if (entry.is_regular_file())
            {
                std::string dest = destinationPath.string();

                if (!confirmOverwrite(dest))
				{
				    std::cout << "Skipped file.\n";
				    jobsSkipped_++;
				    continue;
				}

                std::cout << "\nCopying file: "
                          << sourcePath.string()
                          << "\n";

                TransferSession session(
                    sourcePath.string(),
                    dest);

                if (session.start())
				{
				    
				    filesCopied_++;
				
				    Logger::log(
					    "SUCCESS: Copied folder file\nFrom: " +
					    sourcePath.string() +
					    "\nTo: " +
					    dest +
					    "\nVerification: SHA-256 PASSED");
				}
            }
        }

        return true;
    }
    catch (const std::exception& e)
    {
        std::cout << "\nERROR copying folder: "
                  << e.what()
                  << "\n";

        return false;
    }
}

void TransferManager::printSessionSummary()
{
    std::cout << "\n====================================\n";
    std::cout << "      FILEFLOCK SESSION SUMMARY\n";
    std::cout << "====================================\n";

    std::cout << "Jobs completed: "
              << jobsCompleted_
              << "\n";

    std::cout << "Jobs skipped: "
              << jobsSkipped_
              << "\n";

    std::cout << "Files copied: "
              << filesCopied_
              << "\n";
    
}