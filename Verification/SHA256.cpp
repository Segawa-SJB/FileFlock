#include "SHA256.h"

#include <windows.h>
#include <wincrypt.h>

#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>

std::string sha256File(const std::string& filePath)
{
    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;

    if (!CryptAcquireContext(
            &hProv,
            NULL,
            NULL,
            PROV_RSA_AES,
            CRYPT_VERIFYCONTEXT))
    {
        return "";
    }

    if (!CryptCreateHash(
            hProv,
            CALG_SHA_256,
            0,
            0,
            &hHash))
    {
        CryptReleaseContext(hProv, 0);
        return "";
    }

    std::ifstream file(filePath, std::ios::binary);

    if (!file)
    {
        CryptDestroyHash(hHash);
        CryptReleaseContext(hProv, 0);
        return "";
    }

    const size_t bufferSize = 1024 * 1024; // 1 MB chunks
    std::vector<char> buffer(bufferSize);

    while (file)
    {
        file.read(buffer.data(), bufferSize);
        std::streamsize bytesRead = file.gcount();

        if (bytesRead > 0)
        {
            if (!CryptHashData(
                    hHash,
                    reinterpret_cast<BYTE*>(buffer.data()),
                    static_cast<DWORD>(bytesRead),
                    0))
            {
                CryptDestroyHash(hHash);
                CryptReleaseContext(hProv, 0);
                return "";
            }
        }
    }

    BYTE hash[32];
    DWORD hashSize = sizeof(hash);

    if (!CryptGetHashParam(
            hHash,
            HP_HASHVAL,
            hash,
            &hashSize,
            0))
    {
        CryptDestroyHash(hHash);
        CryptReleaseContext(hProv, 0);
        return "";
    }

    std::ostringstream result;

    result << std::hex << std::setfill('0');

    for (DWORD i = 0; i < hashSize; i++)
    {
        result << std::setw(2)
               << static_cast<int>(hash[i]);
    }

    CryptDestroyHash(hHash);
    CryptReleaseContext(hProv, 0);

    return result.str();
}