#pragma once

#include <string>

class Verifier
{
public:
    static bool verifySize(
        const std::string& source,
        const std::string& destination);

    static bool verifySHA256(
        const std::string& source,
        const std::string& destination);
};