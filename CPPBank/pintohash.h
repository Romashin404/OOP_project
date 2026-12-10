#ifndef PINTOHASH_H
#define PINTOHASH_H
#include <string>

class PinToHash
{
public:
    static std::string hashPIN(const std::string& pin);
    static bool verifyPIN(const std::string& pin, const std::string& hash);
};

#endif // PINTOHASH_H
