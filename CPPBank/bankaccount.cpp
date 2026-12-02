#include "bankaccount.h"
#include <limits>

BankAccount::BankAccount(std::string holder, std::string number, std::string pin_in)
: card_holder(holder), card_number(number), pin(pin_in) {
}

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
        history.push_back("Пополнение: " + std::to_string(amount) + " руб. Баланс: " + std::to_string(balance) + " руб.");
        return true;
    }
}

bool BankAccount::withdraw(int amount) {
    if (amount <= 0 || amount > balance) {
        return false;
    }
    else {
        balance -= amount;
        history.push_back("Снятие: " + std::to_string(amount) + " руб. Баланс: " + std::to_string(balance) + " руб.");
        return true;
    }
}

const std::vector<std::string>& BankAccount::getHistory() const {
    return history;
}

bool BankAccount::authenticate(const std::string& number, const std::string& pin_in) const {
    if (number == card_number && pin_in == pin) {
        return true;
    }
    else {
        return false;
    }
}

std::string BankAccount::getCardHolder() const {
    return card_holder;
}