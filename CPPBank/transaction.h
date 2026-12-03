#ifndef TRANSACTION_H
#define TRANSACTION_H
#include <string>
class Transaction
{
    int amount;
    int balance_after;
public:
    Transaction(int amount, int balance_after);
    int getAmount() const;
    int getBalanceAfter() const;
    virtual ~Transaction() = default;
    virtual std::string getDescription() const = 0;
};

#endif // TRANSACTION_H
