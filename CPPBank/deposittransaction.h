#ifndef DEPOSITTRANSACTION_H
#define DEPOSITTRANSACTION_H
#include "transaction.h"



class DepositTransaction : public Transaction
{
public:
    DepositTransaction(int amount, int balance_after);
    std::string getDescription() const override;
};


#endif // DEPOSITTRANSACTION_H
