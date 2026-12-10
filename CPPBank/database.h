#ifndef DATABASE_H
#define DATABASE_H
#include <QSqlDatabase>
#include <QString>

class Database
{
    QSqlDatabase db;
public:
    Database();
    bool open(const QString& filePath);
    bool initialize();
    bool createAccount(const QString& holder, const QString& cardNumber, const QString& pinHash);
};

#endif // DATABASE_H
