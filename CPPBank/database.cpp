#include "database.h"
#include <QSqlQuery>
#include <stdexcept>

Database::Database() {}

bool Database::open(const QString& filePath) {
    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(filePath);
    return db.open();
}

bool Database::initialize() {
    if (db.isOpen() == false) {
        return false;
    }
    QSqlQuery query(db);
    if (query.exec("PRAGMA foreign_keys = ON") == false) {
        return false;
    }

    if (query.exec("CREATE TABLE IF NOT EXISTS accounts (id INTEGER PRIMARY KEY, "
               "card_holder TEXT NOT NULL, "
               "card_number TEXT NOT NULL UNIQUE, "
               "pin_hash TEXT NOT NULL, "
                   "balance INTEGER NOT NULL DEFAULT 0 CHECK (balance >= 0))") == false) {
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
    if (db.isOpen() == false) {
        return false;
    }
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
    if (db.isOpen() == false) {
        throw std::runtime_error("Не удалось открыть базу данных");
    }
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

    if (db.isOpen() == false) {
        throw std::runtime_error("Не удалось открыть базу данных");
    }

    QSqlQuery query(db);

    if (query.prepare("SELECT id, card_holder, card_number, pin_hash, balance "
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
        if (!ok) {
            throw std::runtime_error("Не удалось прочитать баланс");
        }
        result = found;
        return true;
    }
}