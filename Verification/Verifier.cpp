#include "Verifier.h"
#include "SHA256.h"
#include "../Core/SizeFormatter.h"

#include <filesystem>
#include <iostream>
#include <fstream>

namespace fs = std::filesystem;

bool Verifier::verifySize(
    const std::string& source,
    const std::string& destination)
{
    try
    {
        auto sourceSize = fs::file_size(source);
        auto destinationSize = fs::file_size(destination);

        std::cout << "\nRunning verification...\n";

        std::cout << "Source Size: "
		          << formatBytes(sourceSize)
		          << "\n";

        std::cout << "Destination Size: "
		          << formatBytes(destinationSize)
		          << "\n";

        if (sourceSize == destinationSize)
        {
            std::cout
                << "[PASSED] Size verification passed\n";

            return true;
        }

        std::cout
            << "[FAILED] Size verification failed\n";

        return false;
    }
    catch (...)
    {
        std::cout
            << "[ERROR] Verification error\n";

        return false;
    }
}
bool Verifier::verifySHA256(
    const std::string& source,
    const std::string& destination)
{
    std::cout << "\nRunning SHA-256 verification...\n";

    std::string sourceHash = sha256File(source);
    std::string destinationHash = sha256File(destination);

    std::cout << "Source SHA-256: "
              << sourceHash
              << "\n";

    std::cout << "Destination SHA-256: "
              << destinationHash
              << "\n";

    if (sourceHash == destinationHash)
    {
        std::cout << "[PASSED] SHA-256 verification passed\n";
        return true;
    }

    std::cout << "[FAILED] SHA-256 verification failed\n";
    return false;
}