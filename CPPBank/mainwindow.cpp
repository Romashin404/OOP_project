#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "admindialog.h"
#include <stdexcept>
#include <QStandardPaths>
#include <QDir>
#include <QMessageBox>
#include <sodium.h>
#include "pintohash.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , atm(database)
{
    ui->setupUi(this);
    ui->screenStack->setCurrentWidget(ui->loginPage);

    if (sodium_init() < 0) {
        QMessageBox::critical(this, "Ошибка хэширования", "Не удалось инициализировать библиотеку для хэширования");
        ui->loginButton->setEnabled(false);
        return;
    }

    QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    if (dataPath.isEmpty()) {
        QMessageBox::critical(this, "Ошибка базы данных (SQL)", "Не удалось определить папку для хранения данных");
        ui->loginButton->setEnabled(false);
        return;
    }

    if (QDir().mkpath(dataPath) == false) {
        QMessageBox::critical(this, "Ошибка базы данных (SQL)", "Не удалось создать папку для хранения данных");
        ui->loginButton->setEnabled(false);
        return;
    }

    if (database.open(dataPath + "/cppbank.sqlite") == false) {
        QMessageBox::critical(this, "Ошибка базы данных (SQL)", "Не удалось открыть файл базы данных");
        ui->loginButton->setEnabled(false);
        return;
    }

    if (database.initialize() == false) {
        QMessageBox::critical(this, "Ошибка базы данных (SQL)", "Не удалось обработать таблицы базы данных");
        ui->loginButton->setEnabled(false);
        return;
    }

    try {
        QString cardNumber = "1111111111111111";
        if (database.accountExists(cardNumber) == false) {
            QString hash = QString::fromStdString(PinToHash::hashPIN("0376"));
            if (database.createAccount("DEMYANOV ROMAN", cardNumber, hash) == false) {
                throw std::runtime_error("Не удалось создать тестовый счёт");
            }
        }
    }
    catch (const std::runtime_error&) {
        QMessageBox::critical(this, "Ошибка подготовки данных", "Не удалось подготовить тестовый счёт");
        ui->loginButton->setEnabled(false);
        return;
    }

    connect(ui->loginButton, &QPushButton::clicked, this, &MainWindow::onLoginButtonClicked);
    connect(ui->logoutButton, &QPushButton::clicked, this, &MainWindow::onLogoutButtonClicked);
    connect(ui->depositButton, &QPushButton::clicked, this, &MainWindow::onDepositButtonClicked);
    connect(ui->withdrawButton, &QPushButton::clicked, this, &MainWindow::onWithdrawButtonClicked);
    connect(ui->historyListButton, &QPushButton::clicked, this, &MainWindow::onHistoryListButtonClicked);
    connect(ui->backToAccPageButton, &QPushButton::clicked, this, &MainWindow::onBackToAccPageButtonClicked);
    connect(ui->adminPanelButton, &QPushButton::clicked, this, [this] {
        onLogoutButtonClicked();
        AdminDialog dialog(database, this);
        dialog.exec();
    });
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onLoginButtonClicked()
{
    try {
        LoginResult result = atm.login(ui->cardNumberEdit->text().toStdString(), ui->pinEdit->text().toStdString());
        if (result == LoginResult::Success) {
            ui->errorLabel->clear();
            ui->balanceLabel->setText("Баланс: " + QString::number(atm.getBalance()) + " руб.");
            ui->screenStack->setCurrentWidget(ui->accountPage);
            ui->pinEdit->clear();
        }
        else if (result == LoginResult::InvalidCard) {
            ui->errorLabel->setText("Неизвестный номер карты");
            ui->pinEdit->clear();
        }
        else if (result == LoginResult::InvalidPin) {
            ui->errorLabel->setText("Неверный PIN");
            ui->pinEdit->clear();
        }
        else if (result == LoginResult::Blocked) {
            ui->errorLabel->setText("Вход временно ограничен. \nПопробуйте еще раз через минуту");
            ui->pinEdit->clear();
        }
    }
    catch (const std::runtime_error&) {
        onLogoutButtonClicked();
        ui->errorLabel->setText("Ошибка базы данных");
    }
}

void MainWindow::onLogoutButtonClicked()
{
    atm.logout();
    ui->amountEdit->clear();
    ui->historyListWidget->clear();
    ui->operationMessageLabel->clear();
    ui->cardNumberEdit->clear();
    ui->pinEdit->clear();
    ui->errorLabel->clear();
    ui->screenStack->setCurrentWidget(ui->loginPage);
    ui->cardNumberEdit->setFocus();
}

void MainWindow::onDepositButtonClicked()
{
    bool ok = false;
    int amount = ui->amountEdit->text().toInt(&ok);
    if (ok == false) {
        ui->operationMessageLabel->setText("Введите целую сумму в рублях");
        return;
    }

    try {
        if (atm.deposit(amount)) {
            ui->balanceLabel->setText("Баланс: " + QString::number(atm.getBalance()) + " руб.");
            ui->operationMessageLabel->setText("Счёт пополнен");
            ui->amountEdit->clear();
        }
        else {
            ui->operationMessageLabel->setText("Сумма неположительная или превышает допустимый баланс");
        }
    }
    catch (const std::runtime_error&) {
        onLogoutButtonClicked();

        QMessageBox::critical(this, "Ошибка операции", "Не удалось обновить данные");
    }
}

void MainWindow::onWithdrawButtonClicked()
{
    bool ok = false;
    int amount = ui->amountEdit->text().toInt(&ok);
    if (ok == false) {
        ui->operationMessageLabel->setText("Введите целую сумму в рублях");
        return;
    }
    try {
        if (atm.withdraw(amount)) {
            ui->balanceLabel->setText("Баланс: " + QString::number(atm.getBalance()) + " руб.");
            ui->operationMessageLabel->setText("Средства сняты");
            ui->amountEdit->clear();
        }
        else {
            ui->operationMessageLabel->setText("Сумма неположительная или превышает баланс");
        }
    }
    catch (const std::runtime_error&) {
        onLogoutButtonClicked();

        QMessageBox::critical(this, "Ошибка операции", "Не удалось обновить данные");
    }
}

void MainWindow::onHistoryListButtonClicked()
{
    ui->amountEdit->clear();
    ui->operationMessageLabel->clear();
    ui->historyListWidget->clear();
    try {
        if (atm.getHistory().empty()) {
            ui->historyListWidget->addItem("Операций пока нет");
        }
        else {
            for (const auto& entry : atm.getHistory()) {
                ui->historyListWidget->addItem(QString::fromStdString(entry->getDescription()));
            }
        }
        ui->screenStack->setCurrentWidget(ui->historyListPage);
    }
    catch (const std::logic_error&){
        onLogoutButtonClicked();
        ui->errorLabel->setText("Войдите в аккаунт повторно");
    }
}


void MainWindow::onBackToAccPageButtonClicked()
{
    ui->screenStack->setCurrentWidget(ui->accountPage);
}
