#include "bankaccount.h"
#include "deposittransaction.h"
#include "withdrawtransaction.h"
#include <limits>
#include <utility>

BankAccount::BankAccount(const AccountData& data, std::vector<std::unique_ptr<Transaction>> loadedHistory)
    : id(data.id), card_holder(data.holder), card_number(data.cardNumber), balance(data.balance), history(std::move(loadedHistory)) {}

int BankAccount::getBalance() const {
    return balance;
}

bool BankAccount::deposit(int amount) {
    if (amount <= 0) {
        return false;
    }
    else if (amount > (std::numeric_limits<int>::max() - balance)) {
        return false;
    }
    else {
        balance += amount;
        history.push_back(std::make_unique<DepositTransaction>(amount, balance));
        return true;
    }
}

bool BankAccount::withdraw(int amount) {
    if (amount <= 0 || amount > balance) {
        return false;
    }
    else {
        balance -= amount;
        history.push_back(std::make_unique<WithdrawTransaction>(amount, balance));
        return true;
    }
}

const std::vector<std::unique_ptr<Transaction>>& BankAccount::getHistory() const {
    return history;
}

std::string BankAccount::getCardHolder() const {
    return card_holder;
}

std::int64_t BankAccount::getId() const {
    return id;
}

void BankAccount::updateState(int newBalance, std::vector<std::unique_ptr<Transaction>> loadedHistory) {
    balance = newBalance;
    history = std::move(loadedHistory);
}
