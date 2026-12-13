#include "bank_tests.h"
#include "pintohash.h"
#include <sodium.h>
#include <limits>

void BankTests::initTestCase()
{
    QVERIFY(directory.isValid());
    QVERIFY(sodium_init() >= 0);
    hash = QString::fromStdString(PinToHash::hashPIN("0123"));
}

void BankTests::init()
{
    QTemporaryFile file(directory.filePath("account-XXXXXX"));
    file.setAutoRemove(false);
    QVERIFY(file.open());
    file.close();
    QVERIFY(db.open(file.fileName()));
    QVERIFY(db.initialize());
    QVERIFY(db.createAccount("О'Коннор", QString::fromStdString(card), hash));
    QVERIFY(db.createAccount("Иванов", QString::fromStdString(other), hash));
}

void BankTests::cleanup()
{
    atm.logout();
    db = Database();
    QSqlDatabase::removeDatabase(QSqlDatabase::defaultConnection);
}

void BankTests::localAccount()
{
    AccountData data;
    data.holder = "Петров";
    data.balance = 50;
    BankAccount account(data, {});
    QCOMPARE(account.getCardHolder(), data.holder);
    QVERIFY(!account.deposit(0));
    QVERIFY(!account.deposit(std::numeric_limits<int>::max()));
    QVERIFY(!account.withdraw(0));
    QVERIFY(!account.withdraw(51));
    QVERIFY(account.getHistory().empty());
    QVERIFY(account.deposit(20));
    QVERIFY(account.withdraw(70));
    QCOMPARE(account.getBalance(), 0);
    QCOMPARE(account.getHistory().size(), 2u);
    QCOMPARE(account.getHistory().front()->getBalanceAfter(), 70);
}

void BankTests::pinWithLeadingZero()
{
    const auto second = PinToHash::hashPIN("0123");
    QVERIFY(second != hash.toStdString());
    QVERIFY(PinToHash::verifyPIN("0123", second));
    QVERIFY(!PinToHash::verifyPIN("123", second));
}

void BankTests::lockExpires()
{
    const auto start = QDateTime::currentSecsSinceEpoch();
    QCOMPARE(atm.login(card, "0000"), LoginResult::InvalidPin);
    QCOMPARE(atm.login(card, "0000"), LoginResult::InvalidPin);
    QCOMPARE(atm.login(card, "0000"), LoginResult::Blocked);

    QSqlDatabase::database().close();
    QVERIFY(QSqlDatabase::database(QSqlDatabase::defaultConnection, false).open());
    QCOMPARE(atm.login(card, "0123"), LoginResult::Blocked);
    QCOMPARE(atm.login(other, "0123"), LoginResult::Success);

    AccountData client;
    QVERIFY(db.findAccount(QString::fromStdString(card), client));
    QVERIFY(client.blocked >= start + 60);
    QVERIFY(client.blocked <= QDateTime::currentSecsSinceEpoch() + 60);

    // Минута прошла. Первая ошибка снова считается первой.
    db.updateLoginAttempts(client.id, 3, start - 1);
    QCOMPARE(atm.login(card, "0000"), LoginResult::InvalidPin);
    QCOMPARE(atm.login(card, "0123"), LoginResult::Success);
}

void BankTests::successfulLoginResetsAttempts()
{
    for (int cycle = 0; cycle < 2; ++cycle) {
        QCOMPARE(atm.login(card, "0000"), LoginResult::InvalidPin);
        QCOMPARE(atm.login(card, "0000"), LoginResult::InvalidPin);
        QCOMPARE(atm.login(card, "0123"), LoginResult::Success);
        atm.logout();
    }
}

void BankTests::failedLoginEndsPreviousSession()
{
    QCOMPARE(atm.login(card, "0123"), LoginResult::Success);
    QCOMPARE(atm.login("9999999999999999", "0123"), LoginResult::InvalidCard);
    QVERIFY(!atm.deposit(100));
    QVERIFY(!atm.withdraw(10));
    QVERIFY_THROWS_EXCEPTION(std::logic_error, atm.getBalance());
    QVERIFY_THROWS_EXCEPTION(std::logic_error, atm.getHistory());
}

void BankTests::accountsKeepSeparateLedgers()
{
    QCOMPARE(atm.login(card, "0123"), LoginResult::Success);
    QVERIFY(atm.deposit(500));
    QVERIFY(atm.withdraw(200));
    QCOMPARE(atm.getBalance(), 300);
    atm.logout();
    QCOMPARE(atm.login(other, "0123"), LoginResult::Success);
    QCOMPARE(atm.getBalance(), 0);
    QVERIFY(atm.getHistory().empty());
    QVERIFY(atm.deposit(25));
    atm.logout();
    QSqlDatabase::database().close();
    QVERIFY(QSqlDatabase::database(QSqlDatabase::defaultConnection, false).open());
    QVERIFY(db.initialize());
    QCOMPARE(atm.login(card, "0123"), LoginResult::Success);
    QCOMPARE(atm.getBalance(), 300);
    const auto& entries = atm.getHistory();
    QCOMPARE(entries.size(), 2u);
    QCOMPARE(entries[0]->getAmount(), 500);
    QCOMPARE(entries[0]->getBalanceAfter(), 500);
    QCOMPARE(entries[1]->getAmount(), 200);
    QCOMPARE(entries[1]->getBalanceAfter(), 300);
    QVERIFY(entries[0]->getDescription().find("Пополнение") != std::string::npos);
    QVERIFY(entries[1]->getDescription().find("Снятие") != std::string::npos);
}

void BankTests::amountLimits_data()
{
    QTest::addColumn<bool>("deposit");
    QTest::addColumn<int>("amount");
    QTest::addColumn<bool>("accepted");
    QTest::addColumn<int>("balance");
    const int max = std::numeric_limits<int>::max();
    QTest::newRow("zero deposit") << true << 0 << false << 100;
    QTest::newRow("negative deposit") << true << -1 << false << 100;
    QTest::newRow("zero withdrawal") << false << 0 << false << 100;
    QTest::newRow("negative withdrawal") << false << -1 << false << 100;
    QTest::newRow("last ruble") << false << 100 << true << 0;
    QTest::newRow("one over balance") << false << 101 << false << 100;
    QTest::newRow("maximum balance") << true << max - 100 << true << max;
    QTest::newRow("overflow by one") << true << max - 99 << false << 100;
}

void BankTests::amountLimits()
{
    QFETCH(bool, deposit);
    QFETCH(int, amount);
    QFETCH(bool, accepted);
    QFETCH(int, balance);
    QCOMPARE(atm.login(card, "0123"), LoginResult::Success);
    QVERIFY(atm.deposit(100));
    QCOMPARE(deposit ? atm.deposit(amount) : atm.withdraw(amount), accepted);
    QCOMPARE(atm.getBalance(), balance);
    AccountData saved;
    QVERIFY(db.findAccount(QString::fromStdString(card), saved));
    QCOMPARE(saved.balance, balance);
    QCOMPARE(db.loadHistory(saved.id).size(), accepted ? 2u : 1u);
}

int runWindowTests(int argc, char** argv);

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    BankTests bank;
    int result = QTest::qExec(&bank, argc, argv);
    return result | runWindowTests(argc, argv);
}
