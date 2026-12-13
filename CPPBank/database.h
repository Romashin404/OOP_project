#ifndef DATABASE_H
#define DATABASE_H
#include <QSqlDatabase>
#include <QString>
#include "accountdata.h"
#include <vector>
#include <memory>
#include "transaction.h"

class Database
{
    QSqlDatabase db;
public:
    Database();
    bool open(const QString& filePath);
    bool initialize();
    bool createAccount(const QString& holder, const QString& cardNumber, const QString& pinHash);
    bool accountExists(const QString& cardNumber);
    bool findAccount(const QString& cardNumber, AccountData& result);
    bool applyOperation(std::int64_t accountId, const QString& type, int amount, int& newBalance);
    std::vector<std::unique_ptr<Transaction>> loadHistory(std::int64_t accountId);
    void updateLoginAttempts(std::int64_t accountId, int failedAttempts, long long blocked);
    std::vector<AccountData> loadAccounts();
    void updatePinHash(std::int64_t accountId, const QString& pinHash);
};

#endif // DATABASE_H
