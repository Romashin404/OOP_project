#include "withdrawtransaction.h"

WithdrawTransaction::WithdrawTransaction(int amount, int balance_after)
    : Transaction(amount, balance_after) {
}

std::string WithdrawTransaction::getDescription() const {
    return "Снятие " + std::to_string(getAmount()) + " руб. Баланс: " + std::to_string(getBalanceAfter()) + " руб.";
}