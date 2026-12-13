#ifndef BANKACCOUNT_H
#define BANKACCOUNT_H
#include <string>
#include <vector>
#include <memory>
#include "transaction.h"
#include "accountdata.h"

class BankAccount
{
    std::int64_t id = 0;
    std::string card_holder;
    const std::string card_number;
    int balance = 0;
    std::vector<std::unique_ptr<Transaction>> history;
public:

    explicit BankAccount(const AccountData& data, std::vector<std::unique_ptr<Transaction>> loadedHistory);

    std::int64_t getId() const;

    int getBalance() const;

    bool deposit(int amount);

    bool withdraw(int amount);

    const std::vector<std::unique_ptr<Transaction>>& getHistory() const;

    std::string getCardHolder() const;

    void updateState(int newBalance, std::vector<std::unique_ptr<Transaction>> loadedHistory);
};

#endif
