#ifndef WITHDRAWTRANSACTION_H
#define WITHDRAWTRANSACTION_H
#include "transaction.h"


class WithdrawTransaction : public Transaction
{
public:
    WithdrawTransaction(int amount, int balance_after);
    std::string getDescription() const override;
};

#endif // WITHDRAWTRANSACTION_H
