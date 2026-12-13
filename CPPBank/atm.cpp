#include "atm.h"
#include <stdexcept>
#include "pintohash.h"
#include <utility>
#include <QDateTime>

ATM::ATM(Database& database) : database(database){}

LoginResult ATM::login(const std::string& card_number, const std::string& PIN) {
    logout();

    AccountData found;

    if (database.findAccount(QString::fromStdString(card_number), found) == false) {
        return LoginResult::InvalidCard;
    }

    long long nowTime = QDateTime::currentSecsSinceEpoch();

    if (found.blocked > nowTime) {
        return LoginResult::Blocked;
    }
    else if (found.blocked != 0) {
        found.failedAttempts = 0;
        found.blocked = 0;
    }

    if (PinToHash::verifyPIN(PIN, found.pinHash) == false) {
        found.failedAttempts += 1;

        if (found.failedAttempts >= 3) {
            found.blocked = nowTime + 60;
        }

        database.updateLoginAttempts(found.id, found.failedAttempts, found.blocked);

        if (found.blocked > nowTime) {
            return LoginResult::Blocked;
        }

        return LoginResult::InvalidPin;
    }

    database.updateLoginAttempts(found.id, 0, 0);

    std::vector<std::unique_ptr<Transaction>> history = database.loadHistory(found.id);

    account = std::make_unique<BankAccount>(found, std::move(history));

    return LoginResult::Success;
}

void ATM::logout() {
    account.reset();
}

bool ATM::deposit(int amount) {
    if (!account) {
        return false;
    }

    int newBalance = 0;

    if (database.applyOperation(account->getId(), "deposit", amount, newBalance) == false) {
        return false;
    }

    try {
        account->updateState(newBalance, std::move(database.loadHistory(account->getId())));

        return true;
    }
    catch(const std::runtime_error&) {
        logout();

        throw std::runtime_error("Не удалось обновить данные");
    }
}

bool ATM::withdraw(int amount) {
    if (!account) {
        return false;
    }

    int newBalance = 0;

    if (database.applyOperation(account->getId(), "withdraw", amount, newBalance) == false) {
        return false;
    }

    try {
        account->updateState(newBalance, std::move(database.loadHistory(account->getId())));

        return true;
    }
    catch(const std::runtime_error&) {
        logout();

        throw std::runtime_error("Не удалось обновить данные");
    }
}

int ATM::getBalance() const {
    if (!account) {
        throw std::logic_error("Пользователь не авторизован");
    }
    return account->getBalance();
}

const std::vector<std::unique_ptr<Transaction>>& ATM::getHistory() const {
    if (!account) {
        throw std::logic_error("Пользователь не авторизован");
    }
    return account->getHistory();
}
