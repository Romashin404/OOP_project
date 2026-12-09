#ifndef ATM_H
#define ATM_H
#include "bankaccount.h"

class ATM
{
    BankAccount account{"Michail Ovsyannikov", "1234567891234567", "1234"};
    bool authenticated = false;
public:
    ATM();
    bool login(const std::string& card_number, const std::string& PIN);
    void logout();
    bool deposit(int amount);
    bool withdraw(int amount);
    int getBalance() const;
    const std::vector<std::unique_ptr<Transaction>>& getHistory() const;
};

#endif // ATM_H
