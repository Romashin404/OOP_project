#include "deposittransaction.h"

DepositTransaction::DepositTransaction(int amount, int balance_after)
    : Transaction(amount, balance_after) {
}

std::string DepositTransaction::getDescription() const {
    return "Пополнение на " + std::to_string(getAmount()) + " руб. Баланс: " + std::to_string(getBalanceAfter()) + " руб.";
}