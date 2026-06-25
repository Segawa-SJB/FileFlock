#include "Queue/TransferManager.h"
#include "Logging/Logger.h"

#include <iostream>
#include <string>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

void viewTransferHistory()
{
    std::ifstream logFile("fileflock_log.txt");

    std::cout << "\n====================================\n";
    std::cout << "        TRANSFER HISTORY\n";
    std::cout << "====================================\n\n";

    if (!logFile)
    {
        std::cout << "No transfer history found.\n";
        return;
    }

    std::string line;

    while (std::getline(logFile, line))
    {
        std::cout << line << "\n";
    }
}

void startTransfers()
{
    int jobCount;

    char logChoice;

    std::cout << "Enable logging? (y/n): ";
    std::cin >> logChoice;
    std::cin.ignore();

    Logger::enable(logChoice == 'y' || logChoice == 'Y');

    std::cout << "How many transfer jobs? ";
    std::cin >> jobCount;
    std::cin.ignore();

    TransferManager manager;

    for (int i = 1; i <= jobCount; i++)
    {
        std::string source;
        std::string destination;

        std::cout << "\nJob " << i << " of " << jobCount << "\n";

        std::cout << "Enter source path: ";
        std::getline(std::cin, source);

        if (!fs::exists(source))
        {
            std::cout << "ERROR: Source path does not exist. Skipping.\n";
            continue;
        }

        std::cout << "Enter destination path: ";
        std::getline(std::cin, destination);

        manager.addJob(source, destination);

        std::cout << "Job added to queue.\n";
    }

    manager.execute();

    std::cout << "\nAll queued transfers finished.\n";
}

int main()
{
    int choice;

    do
    {
        std::cout << "====================================\n";
        std::cout << "        ForgePoint Systems\n";
        std::cout << "       FileFlock Core Engine v1.0\n";
        std::cout << "     Verified Transfer Engine\n";
        std::cout << "====================================\n\n";

        std::cout << "1. Start Transfer\n";
        std::cout << "2. View Transfer History\n";
        std::cout << "3. Exit\n\n";

        std::cout << "Choose option: ";
        std::cin >> choice;
        std::cin.ignore();

        if (choice == 1)
        {
            startTransfers();
        }
        else if (choice == 2)
        {
            viewTransferHistory();
        }
        else if (choice == 3)
        {
            std::cout << "\nExiting FileFlock...\n";
        }
        else
        {
            std::cout << "\nInvalid option.\n";
        }

        if (choice != 3)
        {
            std::cout << "\nPress ENTER to continue...";
            std::cin.get();
            std::cout << "\n";
        }

    } while (choice != 3);

    return 0;
}