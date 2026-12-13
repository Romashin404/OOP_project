#include "bank_tests.h"
#include "admindialog.h"
#include <QInputDialog>
#include <QLabel>
#include <QPushButton>
#include <QSqlQuery>
#include <QTableWidget>

// Диалоги ввода открываются по очереди внутри вызова click().
static void answer(QPushButton* button, QStringList replies)
{
    QTimer timer;
    bool unexpected = false;
    QObject::connect(&timer, &QTimer::timeout, [&] {
        auto dialog = qobject_cast<QInputDialog*>(QApplication::activeModalWidget());
        if (!dialog)
            return;
        if (replies.isEmpty()) {
            unexpected = true;
            dialog->reject();
            return;
        }
        dialog->setTextValue(replies.takeFirst());
        dialog->accept();
    });
    timer.start(10);
    button->click();
    QVERIFY(!unexpected);
    QVERIFY(replies.isEmpty());
}

void BankTests::createClient()
{
    AdminDialog panel(db);
    auto table = panel.findChild<QTableWidget*>("clientsTableWidget");
    auto create = panel.findChild<QPushButton*>("createClientButton");
    QVERIFY(table && create);
    QCOMPARE(table->rowCount(), 2);
    const QString number = "0000000000000003";
    answer(create, {"  "});
    answer(create, {"Анна", "1234"});
    answer(create, {"Анна", number, "123x"});
    QCOMPARE(db.loadAccounts().size(), 2u);

    answer(create, {"Анна О'Нил", number, "0456"});
    QCOMPARE(table->rowCount(), 3);
    answer(create, {"Дубликат", number, "7890"});
    QCOMPARE(db.loadAccounts().size(), 3u);
    AccountData saved;
    QVERIFY(db.findAccount(number, saved));
    QCOMPARE(QString::fromStdString(saved.holder), QString("Анна О'Нил"));
    QVERIFY(saved.pinHash != "0456");
    QCOMPARE(atm.login(number.toStdString(), "0456"), LoginResult::Success);
    QCOMPARE(atm.getBalance(), 0);
    QVERIFY(atm.getHistory().empty());
}

void BankTests::manageSelectedClient()
{
    QCOMPARE(atm.login(other, "0123"), LoginResult::Success);
    QVERIFY(atm.deposit(350));
    atm.logout();
    AccountData client;
    QVERIFY(db.findAccount(QString::fromStdString(other), client));
    db.updateLoginAttempts(client.id, 3, QDateTime::currentSecsSinceEpoch() + 60);
    AdminDialog panel(db);
    auto table = panel.findChild<QTableWidget*>("clientsTableWidget");
    auto change = panel.findChild<QPushButton*>("changePinButton");
    auto unblock = panel.findChild<QPushButton*>("unblockClientButton");
    QVERIFY(table && change && unblock);
    const auto matches = table->findItems(QString::fromStdString(other), Qt::MatchExactly);
    QCOMPARE(matches.size(), 1);
    table->selectRow(matches.first()->row());
    answer(change, {"12"});
    QVERIFY(db.findAccount(QString::fromStdString(other), client));
    QCOMPARE(client.pinHash, hash);

    answer(change, {"0789"});
    QCOMPARE(atm.login(other, "0789"), LoginResult::Blocked);
    unblock->click();
    QVERIFY(db.findAccount(QString::fromStdString(other), client));
    QCOMPARE(client.failedAttempts, 0);
    QCOMPARE(client.blocked, 0);
    QCOMPARE(atm.login(other, "0123"), LoginResult::InvalidPin);
    QCOMPARE(atm.login(other, "0789"), LoginResult::Success);
    QCOMPARE(atm.getBalance(), 350);
    QCOMPARE(atm.getHistory().size(), 1u);
    QCOMPARE(atm.login(card, "0123"), LoginResult::Success);
}

void BankTests::clientRequired()
{
    AdminDialog panel(db);
    auto message = panel.findChild<QLabel*>("adminMessageLabel");
    QVERIFY(message);
    for (auto name : {"changePinButton", "unblockClientButton"}) {
        auto button = panel.findChild<QPushButton*>(name);
        QVERIFY(button);
        message->clear();
        button->click();
        QVERIFY(message->text().contains("Выберите клиента"));
    }
}

void BankTests::readOnlyAdmin()
{
    AccountData client;
    QVERIFY(db.findAccount(QString::fromStdString(card), client));
    db.updateLoginAttempts(client.id, 3, QDateTime::currentSecsSinceEpoch() + 60);
    QSqlQuery query;
    QVERIFY(query.exec("PRAGMA query_only = ON"));

    AdminDialog panel(db);
    auto table = panel.findChild<QTableWidget*>("clientsTableWidget");
    auto message = panel.findChild<QLabel*>("adminMessageLabel");
    auto create = panel.findChild<QPushButton*>("createClientButton");
    auto change = panel.findChild<QPushButton*>("changePinButton");
    auto unblock = panel.findChild<QPushButton*>("unblockClientButton");
    QVERIFY(table && message && create && change && unblock);

    answer(create, {"Елена", "0000000000000003", "1234"});
    QVERIFY(message->text().contains("Не удалось создать"));
    QCOMPARE(db.loadAccounts().size(), 2u);

    const auto rows = table->findItems(QString::fromStdString(card), Qt::MatchExactly);
    QCOMPARE(rows.size(), 1);
    table->selectRow(rows.first()->row());
    answer(change, {"1234"});
    QVERIFY(message->text().contains("Не удалось изменить PIN"));
    unblock->click();
    QVERIFY(message->text().contains("Не удалось снять блокировку"));

    AccountData saved;
    QVERIFY(db.findAccount(QString::fromStdString(card), saved));
    QCOMPARE(saved.pinHash, client.pinHash);
    QCOMPARE(saved.failedAttempts, 3);
    QVERIFY(saved.blocked > 0);
}
