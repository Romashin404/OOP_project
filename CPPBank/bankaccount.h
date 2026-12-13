#ifndef BANKACCOUNT_H
#define BANKACCOUNT_H
#include <string>
#include <vector>
#include <memory> //для unique_ptr и make_unique
#include "transaction.h"
#include "accountdata.h"

class BankAccount
{
    std::int64_t id = 0;
    std::string card_holder;
    const std::string card_number;
    //std::string pin;
    int balance = 0;
    std::vector<std::unique_ptr<Transaction>> history;
public:
    //BankAccount(std::string holder, std::string number, std::string pin_in);

    explicit BankAccount(const AccountData& data, std::vector<std::unique_ptr<Transaction>> loadedHistory);

    std::int64_t getId() const;

    int getBalance() const;

    bool deposit(int amount);

    bool withdraw(int amount);

    const std::vector<std::unique_ptr<Transaction>>& getHistory() const; //теперь выводится по указателям на транзакции

    //bool authenticate(const std::string& number, const std::string& pin_in) const;

    std::string getCardHolder() const;

    void updateState(int newBalance, std::vector<std::unique_ptr<Transaction>> loadedHistory);
};

#endif
