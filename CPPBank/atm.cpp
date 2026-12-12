#include "atm.h"
#include <stdexcept>
#include "pintohash.h"

ATM::ATM(Database& database) : database(database){}

bool ATM::login(const std::string& card_number, const std::string& PIN) {
    logout();

    AccountData found;

    if (database.findAccount(QString::fromStdString(card_number), found) == false) {
        return false;
    }

    if (PinToHash::verifyPIN(PIN, found.pinHash) == false) {
        return false;
    }

    account = std::make_unique<BankAccount>(found);

    authenticated = true;

    return authenticated;
}

void ATM::logout() {
    authenticated = false;
    account.reset();
}

bool ATM::deposit(int amount) {
    if (authenticated == false) {
        return false;
    }
    else {
        return account->deposit(amount);
    }
}

bool ATM::withdraw(int amount) {
    if (authenticated == false) {
        return false;
    }
    else {
        return account->withdraw(amount);
    }
}

int ATM::getBalance() const {
    if (authenticated == false) {
        throw std::logic_error("Пользователь не авторизован");
    }
    else {
        return account->getBalance();
    }
}

const std::vector<std::unique_ptr<Transaction>>& ATM::getHistory() const {
    if (authenticated == false) {
        throw std::logic_error("Пользователь не авторизован");
    }
    else {
        return account->getHistory();
    }
}
