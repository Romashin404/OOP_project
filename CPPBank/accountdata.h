#ifndef ACCOUNTDATA_H
#define ACCOUNTDATA_H
#include <string>
#include <cstdint>

struct AccountData {
    std::int64_t id = 0;
    std::string holder;
    std::string cardNumber;
    std::string pinHash;
    int balance = 0;
};

#endif
