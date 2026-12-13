#include "database.h"
#include <QSqlQuery>
#include <stdexcept>
#include <limits>
#include "deposittransaction.h"
#include "withdrawtransaction.h"

Database::Database() {}

bool Database::open(const QString& filePath) {
    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(filePath);
    return db.open();
}

bool Database::initialize() {
    QSqlQuery query(db);

    if (query.exec("PRAGMA foreign_keys = ON") == false) {
        return false;
    }

    if (query.exec("CREATE TABLE IF NOT EXISTS accounts (id INTEGER PRIMARY KEY, "
                   "card_holder TEXT NOT NULL, "
                   "card_number TEXT NOT NULL UNIQUE, "
                   "pin_hash TEXT NOT NULL, "
                   "balance INTEGER NOT NULL DEFAULT 0 CHECK (balance >= 0), "
                   "failed_attempts INTEGER NOT NULL DEFAULT 0, "
                   "blocked INTEGER NOT NULL DEFAULT 0)") == false) {
        return false;
    }

    if (query.exec("CREATE TABLE IF NOT EXISTS transactions (id INTEGER PRIMARY KEY, "
                   "account_id INTEGER NOT NULL REFERENCES accounts(id), "
                   "type TEXT NOT NULL CHECK (type IN ('deposit', 'withdraw')), "
                   "amount INTEGER NOT NULL CHECK (amount > 0), "
                   "balance_after INTEGER NOT NULL CHECK (balance_after >= 0),"
                   "create_time TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)") == false) {
        return false;
    }

    return true;
}

bool Database::createAccount(const QString& holder, const QString& cardNumber, const QString& pinHash) {
    QSqlQuery query(db);

    if (query.prepare("INSERT INTO accounts (card_holder, card_number, pin_hash) "
                      "VALUES (:holder, :number, :hash)") == false) {
        return false;
    }

    query.bindValue(":holder", holder);
    query.bindValue(":number", cardNumber);
    query.bindValue(":hash", pinHash);

    return query.exec();
}

bool Database::accountExists(const QString& cardNumber) {
    QSqlQuery query(db);

    if (query.prepare("SELECT 1 FROM accounts WHERE card_number = :number LIMIT 1") == false) {
        throw std::runtime_error("Не удалось подготовить запрос");
    }

    query.bindValue(":number", cardNumber);

    if (query.exec() == false) {
        throw std::runtime_error("Не удалось выполнить запрос");
    }

    return query.next();
}

bool Database::findAccount(const QString& cardNumber, AccountData& result) {
    QSqlQuery query(db);

    if (query.prepare("SELECT id, card_holder, card_number, pin_hash, balance, failed_attempts, blocked "
                      "FROM accounts "
                      "WHERE card_number = :number "
                      "LIMIT 1") == false) {
        throw std::runtime_error("Не удалось подготовить запрос");
    }

    query.bindValue(":number", cardNumber);

    if (query.exec() == false) {
        throw std::runtime_error("Не удалось выполнить запрос");
    }

    if (query.next() == false) {
        return false;
    }
    else {
        AccountData found;

        bool ok = false;

        found.id = query.value(0).toLongLong();
        found.holder = query.value(1).toString().toStdString();
        found.cardNumber = query.value(2).toString().toStdString();
        found.pinHash = query.value(3).toString().toStdString();
        found.balance = query.value(4).toInt(&ok);
        found.failedAttempts = query.value(5).toInt();
        found.blocked = query.value(6).toLongLong();

        if (!ok) {
            throw std::runtime_error("Не удалось прочитать баланс");
        }

        result = found;
        return true;
    }
}

bool Database::applyOperation(std::int64_t accountId, const QString& type, int amount, int& newBalance) {
    if (amount <= 0) {
        return false;
    }

    if (db.transaction() == false) {
        throw std::runtime_error("Ошибка транзакции");
    }

    QSqlQuery query(db);

    try {
        if (query.prepare("SELECT balance FROM accounts WHERE id = :id") == false) {
            throw std::runtime_error("Не удалось подготовить запрос");
        }

        query.bindValue(":id", accountId);

        if (query.exec() == false) {
            throw std::runtime_error("Не удалось выполнить запрос");
        }

        if (query.next() == false) {
            db.rollback();
            return false;
        }

        bool ok = false;

        int balance = query.value(0).toInt(&ok);

        if (ok == false) {
            throw std::runtime_error("Не удалось прочитать баланс");
        }

        query.finish();

        int updatedBalance = balance;

        if (type == "deposit") {
            if (amount > std::numeric_limits<int>::max() - updatedBalance) {
                db.rollback();
                return false;
            }
            else {
                updatedBalance += amount;
            }
        }
        else if (type == "withdraw") {
            if (amount > updatedBalance) {
                db.rollback();
                return false;
            }
            else {
                updatedBalance -= amount;
            }
        }

        if (query.prepare("UPDATE accounts SET balance = :balance WHERE id = :id") == false) {
            throw std::runtime_error("Не удалось подготовить запрос");
        }

        query.bindValue(":balance", updatedBalance);
        query.bindValue(":id", accountId);

        if (query.exec() == false) {
            throw std::runtime_error("Не удалось выполнить запрос");
        }

        if (query.prepare("INSERT INTO transactions (account_id, type, amount, balance_after)"
                          "VALUES (:id, :type, :amount, :balance)") == false) {
            throw std::runtime_error("Не удалось подготовить запрос");
        }

        query.bindValue(":balance", updatedBalance);
        query.bindValue(":id", accountId);
        query.bindValue(":type", type);
        query.bindValue(":amount", amount);

        if (query.exec() == false) {
            throw std::runtime_error("Не удалось выполнить запрос");
        }

        if (db.commit() == false) {
            throw std::runtime_error("Не удалось закоммитить транзакцию");
        }

        newBalance = updatedBalance;

        return true;
    }
    catch (...) {
        db.rollback();
        throw;
    }
}

std::vector<std::unique_ptr<Transaction>> Database::loadHistory(std::int64_t accountId) {
    std::vector<std::unique_ptr<Transaction>> history;
    QSqlQuery query(db);

    if (query.prepare("SELECT type, amount, balance_after "
                      "FROM transactions "
                      "WHERE account_id = :id "
                      "ORDER BY id") == false) {
        throw std::runtime_error("Не удалось подготовить запрос");
    }

    query.bindValue(":id", accountId);

    if (query.exec() == false) {
        throw std::runtime_error("Не удалось выполнить запрос");
    }

    while(query.next()) {
        bool ok = false;

        QString type = query.value(0).toString();
        int amount = query.value(1).toInt(&ok);

        if (!ok) {
            throw std::runtime_error("Не удалось прочитать сумму");
        }

        int balance_after = query.value(2).toInt(&ok);

        if (!ok) {
            throw std::runtime_error("Не удалось прочитать остаток на балансе");
        }

        if (type == "deposit") {
            history.push_back(std::make_unique<DepositTransaction>(amount, balance_after));
        }
        else if (type == "withdraw") {
            history.push_back(std::make_unique<WithdrawTransaction>(amount, balance_after));
        }
    }

    return history;
}

void Database::updateLoginAttempts(std::int64_t accountId, int failedAttempts, long long blocked) {
    QSqlQuery query(db);

    if (query.prepare("UPDATE accounts "
                      "SET failed_attempts = :attempts, blocked = :blocked "
                      "WHERE id = :id") == false) {
        throw std::runtime_error("Не удалось подготовить запрос");
    }

    query.bindValue(":attempts", failedAttempts);
    query.bindValue(":blocked", blocked);
    query.bindValue(":id", accountId);

    if (query.exec() == false) {
        throw std::runtime_error("Не удалось выполнить запрос");
    }
}
std::vector<AccountData> Database::loadAccounts() {
    QSqlQuery query(db);
    if (!query.exec("SELECT id, card_holder, card_number, balance, failed_attempts, blocked "
                    "FROM accounts ORDER BY id")) {
        throw std::runtime_error("Не удалось загрузить клиентов");
    }

    std::vector<AccountData> accounts;
    while (query.next()) {
        AccountData data;
        data.id = query.value(0).toLongLong();
        data.holder = query.value(1).toString().toStdString();
        data.cardNumber = query.value(2).toString().toStdString();
        bool ok = false;
        data.balance = query.value(3).toInt(&ok);
        if (!ok) {
            throw std::runtime_error("Не удалось прочитать баланс");
        }
        data.failedAttempts = query.value(4).toInt();
        data.blocked = query.value(5).toLongLong();
        accounts.push_back(data);
    }
    return accounts;
}

void Database::updatePinHash(std::int64_t accountId, const QString& pinHash) {
    QSqlQuery query(db);
    if (!query.prepare("UPDATE accounts SET pin_hash = :hash WHERE id = :id")) {
        throw std::runtime_error("Не удалось подготовить изменение PIN");
    }
    query.bindValue(":hash", pinHash);
    query.bindValue(":id", accountId);
    if (!query.exec() || query.numRowsAffected() != 1) {
        throw std::runtime_error("Не удалось изменить PIN");
    }
}
