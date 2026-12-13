#ifndef ATM_H
#define ATM_H
#include "bankaccount.h"
#include "database.h"
#include <memory>

enum class LoginResult {
    Success,
    InvalidCard,
    InvalidPin,
    Blocked
};

class ATM
{
    std::unique_ptr<BankAccount> account;
    Database& database;
public:
    explicit ATM(Database& database); //запрещает компилятору использовать этот конструктор для неявного преобразования Database в ATM
    LoginResult login(const std::string& card_number, const std::string& PIN);
    void logout();
    bool deposit(int amount);
    bool withdraw(int amount);
    int getBalance() const;
    const std::vector<std::unique_ptr<Transaction>>& getHistory() const;
};

#endif // ATM_H
