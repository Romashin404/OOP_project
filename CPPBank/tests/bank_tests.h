#pragma once

#include "atm.h"
#include <QtTest>

class BankTests : public QObject
{
    Q_OBJECT
    const std::string card = "0000000000000001";
    const std::string other = "0000000000000002";
    QString hash;
    QTemporaryDir directory;
    Database db;
    ATM atm{db};

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void localAccount();
    void pinWithLeadingZero();
    void lockExpires();
    void successfulLoginResetsAttempts();
    void failedLoginEndsPreviousSession();
    void accountsKeepSeparateLedgers();
    void amountLimits_data();
    void amountLimits();

    void journalFailureRollsBackBalance();

    void createClient();
    void manageSelectedClient();
    void clientRequired();
    void readOnlyAdmin();

    void missingAccount();
    void invalidBalance();
    void unreadableHistory_data();
    void unreadableHistory();
    void readerPreventsCommit();
};
