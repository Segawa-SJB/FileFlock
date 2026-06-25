#include "TransferSession.h"
#include "../Verification/Verifier.h"
#include "../Core/SizeFormatter.h"

#include <fstream>
#include <iostream>
#include <iomanip>
#include <chrono>
#include <filesystem>
#include <thread>
#include <conio.h>

TransferSession::TransferSession(
    const std::string& source,
    const std::string& destination)
    : source_(source),
      destination_(destination)
{
}

void TransferSession::listenForControls()
{
    while (!cancelled_)
    {
        if (_kbhit())
        {
            char key = _getch();

            if (key == 'p' || key == 'P')
            {
                paused_ = !paused_;

                if (paused_)
                {
                    std::cout << "\nPaused. Press P to resume.\n";
                }
                else
                {
                    std::cout << "\nResumed.\n";
                }
            }

            if (key == 'c' || key == 'C')
            {
                cancelled_ = true;
                std::cout << "\nCancel requested.\n";
                break;
            }
        }

        std::this_thread::sleep_for(
            std::chrono::milliseconds(100));
    }
}

bool TransferSession::start()
{
    cancelled_ = false;
    paused_ = false;

    if (std::filesystem::exists(source_) &&
        std::filesystem::exists(destination_) &&
        std::filesystem::equivalent(source_, destination_))
    {
        std::cout << "\nERROR: Source and destination are the same file.\n";
        return false;
    }

    std::ifstream src(source_, std::ios::binary | std::ios::ate);

    if (!src)
    {
        std::cout << "\nERROR: Could not open source file.\n";
        return false;
    }

    long long resumePosition = 0;

	if (std::filesystem::exists(destination_))
	{
	    long long sourceSize = getFileSize(source_);
	    long long destinationSize = getFileSize(destination_);
	
	    if (destinationSize > 0 && destinationSize < sourceSize)
	    {
	        char choice;
	
	        std::cout << "\nPartial file detected.\n";
	        std::cout << "Already copied: "
	                  << formatBytes(destinationSize)
	                  << "\n";
	
	        std::cout << "Resume transfer? (y/n): ";
	        std::cin >> choice;
	        std::cin.ignore();
	
	        if (choice == 'y' || choice == 'Y')
	        {
	            resumePosition = destinationSize;
	        }
	    }
	}
	
	std::ofstream dst;
	
	if (resumePosition > 0)
	{
	    dst.open(destination_, std::ios::binary | std::ios::app);
	}
	else
	{
	    dst.open(destination_, std::ios::binary);
	}

    if (!dst)
    {
        std::cout << "\nERROR: Could not create destination file.\n";
        return false;
    }

    //std::cout << "\nControls: P = Pause/Resume | C = Cancel\n";

    //std::thread controlThread(
    //    &TransferSession::listenForControls,
    //    this);

    std::streamsize totalSize = src.tellg();
    src.seekg(0, std::ios::beg);
    
    if (resumePosition > 0)
	{
	    src.seekg(resumePosition, std::ios::beg);
	}

    const int bufferSize = 1024 * 1024;
    char buffer[bufferSize];

    std::streamsize copied = resumePosition;
    auto startTime = std::chrono::steady_clock::now();

    while (!src.eof() && !cancelled_)
    {
        while (paused_ && !cancelled_)
        {
            std::this_thread::sleep_for(
                std::chrono::milliseconds(200));
        }

        if (cancelled_)
        {
            break;
        }

        src.read(buffer, bufferSize);
        std::streamsize bytesRead = src.gcount();

        if (bytesRead > 0)
        {
            dst.write(buffer, bytesRead);
            copied += bytesRead;

            auto now = std::chrono::steady_clock::now();
            std::chrono::duration<double> elapsed = now - startTime;

            double seconds = elapsed.count();
            double progress = (copied * 100.0) / totalSize;
            double copiedMB = copied / (1024.0 * 1024.0);

            double speed = 0.0;
            if (seconds > 0.01)
            {
                speed = copiedMB / seconds;
            }

            double remainingMB =
                (totalSize - copied) / (1024.0 * 1024.0);

            double eta = 0.0;
            if (speed > 0.0)
            {
                eta = remainingMB / speed;
            }

            std::cout << "\rProgress: "
                      << std::fixed
                      << std::setprecision(2)
                      << progress
                      << "% | Speed: "
                      << speed
                      << " MB/s | ETA: "
                      << eta
                      << "s ";
        }
    }
    // Console controls disabled for GUI Alpha
    //cancelled_ = true;

    //if (controlThread.joinable())
    //{
       // controlThread.join();
    //}

    if (copied < totalSize)
	{
	    std::cout << "\n\nTransfer cancelled.\n";
	    std::cout << "Copied before cancel: "
	              << std::fixed
	              << std::setprecision(2)
	              << copied / (1024.0 * 1024.0)
	              << " MB\n";
	
	    char choice;
	    std::cout << "Delete incomplete file? (y/n): ";
	    std::cin >> choice;
	    std::cin.ignore();
	
	    if (choice == 'y' || choice == 'Y')
	    {
	        dst.close();
	        src.close();
	
	        std::filesystem::remove(destination_);
	
	        std::cout << "Incomplete file deleted.\n";
	    }
	
	    return false;
	}

    auto endTime = std::chrono::steady_clock::now();
    std::chrono::duration<double> totalElapsed = endTime - startTime;

    double totalSeconds = totalElapsed.count();
    double totalMB = copied / (1024.0 * 1024.0);

    double averageSpeed = 0.0;
    if (totalSeconds > 0.01)
    {
        averageSpeed = totalMB / totalSeconds;
    }

    std::cout << "\n\nTransfer complete.\n";
    std::cout << "Total copied: "
	          << formatBytes(copied)
	          << "\n";
    std::cout << "Total time: "
              << totalSeconds
              << " seconds\n";
    std::cout << "Average speed: "
          << averageSpeed
          << " MB/s\n";

	// Close files before verification
	src.close();
	dst.close();
	
	bool sizeOk = Verifier::verifySize(
    source_,
    destination_);

	bool shaOk = false;
	
	if (sizeOk)
	{
	    shaOk = Verifier::verifySHA256(
	        source_,
	        destination_);
	}
	
	return true;
	
}

long long TransferSession::getFileSize(const std::string& path) const
{
    if (!std::filesystem::exists(path))
    {
        return 0;
    }

    return static_cast<long long>(
        std::filesystem::file_size(path));
}

bool TransferSession::destinationExists() const
{
    return std::filesystem::exists(destination_);
}