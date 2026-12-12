#ifndef DATABASE_H
#define DATABASE_H
#include <QSqlDatabase>
#include <QString>
#include "accountdata.h"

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
};

#endif // DATABASE_H
