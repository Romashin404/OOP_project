#include "bank_tests.h"
#include <QSqlQuery>

void BankTests::journalFailureRollsBackBalance()
{
    QCOMPARE(atm.login(card, "0123"), LoginResult::Success);
    QVERIFY(atm.deposit(100));
    QSqlQuery query;
    QVERIFY(query.exec("CREATE TEMP TRIGGER reject_entry BEFORE INSERT ON transactions "
                       "BEGIN SELECT RAISE(ABORT, 'journal unavailable'); END"));
    QVERIFY_THROWS_EXCEPTION(std::runtime_error, atm.withdraw(40));
    QCOMPARE(atm.getBalance(), 100);
    QVERIFY(query.exec("DROP TRIGGER reject_entry"));
    QVERIFY(atm.withdraw(10));
    QCOMPARE(atm.getBalance(), 90);
    QCOMPARE(atm.getHistory().size(), 2u);
}

void BankTests::missingAccount()
{
    int balance = 0;
    QVERIFY(!db.applyOperation(-1, "deposit", 100, balance));
    QVERIFY(db.loadHistory(-1).empty());
    QVERIFY(db.accountExists(QString::fromStdString(card)));
    QVERIFY(!db.accountExists("0000000000000003"));
}

void BankTests::invalidBalance()
{
    // SQLite допускает текст в INTEGER. Ошибочный остаток нельзя принять за ноль.
    QSqlQuery query;
    QVERIFY(query.exec("UPDATE accounts SET balance = 'n/a'"));
    QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.loadAccounts());
    QVERIFY_THROWS_EXCEPTION(std::runtime_error, atm.login(card, "0123"));
}

void BankTests::unreadableHistory_data()
{
    QTest::addColumn<QString>("column");
    QTest::addColumn<int>("change");
    QTest::newRow("invalid amount") << "amount" << 30;
    QTest::newRow("invalid balance") << "balance_after" << -30;
}

void BankTests::unreadableHistory()
{
    QFETCH(QString, column);
    QFETCH(int, change);
    QCOMPARE(atm.login(card, "0123"), LoginResult::Success);
    QVERIFY(atm.deposit(100));

    // Старая запись испорчена. Новая операция уже сохранена к моменту чтения истории.
    QSqlQuery query;
    QVERIFY(query.exec("UPDATE transactions SET " + column + " = 'n/a'"));
    if (change > 0) {
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, atm.deposit(change));
    } else {
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, atm.withdraw(-change));
    }
    QVERIFY_THROWS_EXCEPTION(std::logic_error, atm.getBalance());

    AccountData saved;
    QVERIFY(db.findAccount(QString::fromStdString(card), saved));
    QCOMPARE(saved.balance, 100 + change);
    QVERIFY(query.exec("SELECT count(*) FROM transactions"));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toInt(), 2);
}

void BankTests::readerPreventsCommit()
{
    QCOMPARE(atm.login(card, "0123"), LoginResult::Success);
    QVERIFY(atm.deposit(100));
    QSqlQuery settings;
    QVERIFY(settings.exec("PRAGMA busy_timeout = 0"));
    settings.finish();

    // В обычном режиме SQLite открытый читатель мешает завершить запись.
    auto removeReader = qScopeGuard([] { QSqlDatabase::removeDatabase("reader"); });
    {
        auto reader = QSqlDatabase::addDatabase("QSQLITE", "reader");
        reader.setDatabaseName(QSqlDatabase::database().databaseName());
        QVERIFY(reader.open());
        QVERIFY(reader.transaction());
        QSqlQuery read(reader);
        QVERIFY(read.exec("SELECT balance FROM accounts"));
        QVERIFY(read.next());
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, atm.withdraw(40));
        read.finish();
        QVERIFY(reader.rollback());
    }
    QVERIFY(atm.withdraw(25));
    QCOMPARE(atm.getBalance(), 75);
    QCOMPARE(atm.getHistory().size(), 2u);
}
