#include "mainwindow.h"
#include "admindialog.h"
#include <QtTest>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlQuery>
#include <QStackedWidget>

class WindowTests : public QObject
{
    Q_OBJECT
    QString path;
    QString warning;
    QTimer messages;

private slots:
    void init();
    void cleanup();
    void wrongPinBlocksLogin();
    void invalidAmounts();
    void balanceAndHistory();
    void openAdminPanel();
    void readOnlyAccount();
    void oldDatabase();
    void damagedDatabase();
    void databasePathOccupied();
};

void WindowTests::init()
{
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setApplicationName(QUuid::createUuid().toString(QUuid::WithoutBraces));
    path.clear();
    const auto location = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QVERIFY(!location.isEmpty());
    QVERIFY(QDir().mkpath(QFileInfo(location).absolutePath()));
    QVERIFY(QDir().mkdir(location));
    path = location;
    warning.clear();
    connect(&messages, &QTimer::timeout, this, [this] {
        auto box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (box) {
            warning = box->text();
            box->accept();
        }
    });
    messages.start(10);
}

void WindowTests::cleanup()
{
    messages.stop();
    messages.disconnect(this);
    if (QSqlDatabase::contains())
        QSqlDatabase::removeDatabase(QSqlDatabase::defaultConnection);
    if (!path.isEmpty() && QDir(path).exists())
        QVERIFY(QDir(path).removeRecursively());
}

class TestWindow : public MainWindow
{
public:
    QStackedWidget* pages = findChild<QStackedWidget*>("screenStack");
    QLineEdit* number = findChild<QLineEdit*>("cardNumberEdit");
    QLineEdit* pin = findChild<QLineEdit*>("pinEdit");
    QLineEdit* amount = findChild<QLineEdit*>("amountEdit");
    QLabel* balance = findChild<QLabel*>("balanceLabel");
    QLabel* error = findChild<QLabel*>("errorLabel");
    QListWidget* history = findChild<QListWidget*>("historyListWidget");

    void click(const char* name)
    {
        auto button = findChild<QPushButton*>(name);
        QVERIFY(button);
        button->click();
    }

    void login(const QString& code = "0376")
    {
        number->setText("1111111111111111");
        pin->setText(code);
        click("loginButton");
    }

    QString page() const { return pages->currentWidget()->objectName(); }
};

void WindowTests::wrongPinBlocksLogin()
{
    TestWindow window;
    window.number->setText("0000000000000000");
    window.click("loginButton");
    QVERIFY(!window.error->text().isEmpty());

    window.login("0000");
    QVERIFY(window.pin->text().isEmpty());
    window.login("0000");
    window.login("0000");
    QVERIFY(window.error->text().contains("временно"));
    window.login();
    QCOMPARE(window.page(), "loginPage");
}

void WindowTests::invalidAmounts()
{
    TestWindow window;
    window.login();
    auto message = window.findChild<QLabel*>("operationMessageLabel");
    QVERIFY(message);
    for (auto action : {"depositButton", "withdrawButton"}) {
        for (auto value : {"abc", "-1", "0"}) {
            message->clear();
            window.amount->setText(value);
            window.click(action);
            QVERIFY(!message->text().isEmpty());
            QCOMPARE(window.balance->text(), "Баланс: 0 руб.");
        }
    }
    window.click("historyListButton");
    QCOMPARE(window.history->count(), 1);
    QVERIFY(window.history->item(0)->text().contains("Операций пока нет"));
}

void WindowTests::balanceAndHistory()
{
    TestWindow window;
    QCOMPARE(window.page(), "loginPage");
    window.login();
    QCOMPARE(window.page(), "accountPage");
    QVERIFY(window.pin->text().isEmpty());

    window.amount->setText("750");
    window.click("depositButton");
    window.amount->setText("150");
    window.click("withdrawButton");
    QCOMPARE(window.balance->text(), "Баланс: 600 руб.");

    for (int visit = 0; visit < 2; ++visit) {
        window.click("historyListButton");
        QCOMPARE(window.history->count(), 2);
        window.click("backToAccPageButton");
    }
    window.click("logoutButton");
    QCOMPARE(window.page(), "loginPage");
    QVERIFY(window.number->text().isEmpty());
    QCOMPARE(window.history->count(), 0);
}

void WindowTests::openAdminPanel()
{
    TestWindow window;
    window.login();
    bool opened = false;
    QTimer::singleShot(0, &window, [&] {
        auto panel = qobject_cast<AdminDialog*>(QApplication::activeModalWidget());
        if (panel) {
            opened = true;
            panel->reject();
        }
    });
    window.click("adminPanelButton");
    QVERIFY(opened);
    QCOMPARE(window.page(), "loginPage");
    QVERIFY(window.number->text().isEmpty());
}

void WindowTests::readOnlyAccount()
{
    TestWindow window;
    QSqlQuery query;
    window.login();
    window.amount->setText("100");
    window.click("depositButton");

    for (auto action : {"withdrawButton", "depositButton"}) {
        QVERIFY(query.exec("PRAGMA query_only = ON"));
        window.amount->setText("10");
        window.click(action);
        QVERIFY(!warning.isEmpty());
        warning.clear();
        QCOMPARE(window.page(), "loginPage");

        window.login();
        QCOMPARE(window.page(), "loginPage");
        QVERIFY(window.error->text().contains("Ошибка базы данных"));

        QVERIFY(query.exec("PRAGMA query_only = OFF"));
        window.login();
        QCOMPARE(window.page(), "accountPage");
        QCOMPARE(window.balance->text(), "Баланс: 100 руб.");
    }
}

void WindowTests::oldDatabase()
{
    // В первой версии таблицы ещё не было счётчика попыток и времени блокировки.
    {
        auto old = QSqlDatabase::addDatabase("QSQLITE", "oldVersion");
        old.setDatabaseName(path + "/cppbank.sqlite");
        QVERIFY(old.open());
        QSqlQuery query(old);
        QVERIFY(query.exec("CREATE TABLE accounts (id INTEGER PRIMARY KEY, "
                           "card_holder TEXT, card_number TEXT UNIQUE, pin_hash TEXT, "
                           "balance INTEGER DEFAULT 0)"));
    }
    QSqlDatabase::removeDatabase("oldVersion");

    TestWindow window;
    window.login();
    QCOMPARE(window.page(), "loginPage");
    QVERIFY(window.error->text().contains("Ошибка базы данных"));
}

void WindowTests::damagedDatabase()
{
    QVERIFY(QDir().mkpath(path));
    QFile file(path + "/cppbank.sqlite");
    QVERIFY(file.open(QIODevice::WriteOnly));
    QVERIFY(file.write(QByteArray(1024, 'x')) == 1024);
    file.close();

    MainWindow window;
    QVERIFY(!warning.isEmpty());
    QVERIFY(!window.findChild<QPushButton*>("loginButton")->isEnabled());
    QCOMPARE(file.size(), 1024);
}

void WindowTests::databasePathOccupied()
{
    QVERIFY(QDir().mkpath(path + "/cppbank.sqlite"));
    MainWindow window;
    QVERIFY(!warning.isEmpty());
    QVERIFY(!window.findChild<QPushButton*>("loginButton")->isEnabled());
}

int runWindowTests(int argc, char** argv)
{
    WindowTests tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "window_tests.moc"
