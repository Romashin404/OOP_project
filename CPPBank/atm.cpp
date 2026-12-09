#include "atm.h"
#include <stdexcept>

ATM::ATM() {}

bool ATM::login(const std::string& card_number, const std::string& PIN) {
    authenticated = account.authenticate(card_number, PIN);
    return authenticated;
}

void ATM::logout() {
    authenticated = false;
}

bool ATM::deposit(int amount) {
    if (authenticated == false) {
        return false;
    }
    else {
        return account.deposit(amount);
    }
}

bool ATM::withdraw(int amount) {
    if (authenticated == false) {
        return false;
    }
    else {
        return account.withdraw(amount);
    }
}

int ATM::getBalance() const {
    if (authenticated == false) {
        throw std::logic_error("Пользователь не авторизован");
    }
    else {
        return account.getBalance();
    }
}

const std::vector<std::unique_ptr<Transaction>>& ATM::getHistory() const {
    if (authenticated == false) {
        throw std::logic_error("Пользователь не авторизован");
    }
    else {
        return account.getHistory();
    }
}