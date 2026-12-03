#include "transaction.h"

Transaction::Transaction(int amount, int balance_after)
    : amount(amount), balance_after(balance_after){}

int Transaction::getAmount() const {
    return amount;
}

int Transaction::getBalanceAfter() const {
    return balance_after;
}