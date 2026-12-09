#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->screenStack->setCurrentWidget(ui->loginPage);
    connect(ui->loginButton, &QPushButton::clicked, this, &MainWindow::onLoginButtonClicked);
    connect(ui->logoutButton, &QPushButton::clicked, this, &MainWindow::onLogoutButtonClicked);
    connect(ui->depositButton, &QPushButton::clicked, this, &MainWindow::onDepositButtonClicked);
    connect(ui->withdrawButton, &QPushButton::clicked, this, &MainWindow::onWithdrawButtonClicked);
    connect(ui->historyListButton, &QPushButton::clicked, this, &MainWindow::onHistoryListButtonClicked);
    connect(ui->backToAccPageButton, &QPushButton::clicked, this, &MainWindow::onBackToAccPageButtonClicked);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onLoginButtonClicked()
{
    if (atm.login(ui->cardNumberEdit->text().toStdString(), ui->pinEdit->text().toStdString())) {
        ui->errorLabel->clear();
        ui->balanceLabel->setText("Баланс: " + QString::number(atm.getBalance()) + " руб.");
        ui->screenStack->setCurrentWidget(ui->accountPage);
        ui->pinEdit->clear();
    }
    else {
        ui->errorLabel->setText("Неверный номер карты или PIN");
        ui->pinEdit->clear();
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
    else {
        if (atm.deposit(amount)) {
            ui->balanceLabel->setText("Баланс: " + QString::number(atm.getBalance()) + " руб.");
            ui->operationMessageLabel->setText("Счёт пополнен");
            ui->amountEdit->clear();
        }
        else {
            ui->operationMessageLabel->setText("Сумма неположительная или превышает допустимый баланс");
        }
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
    else {
        if (atm.withdraw(amount)) {
            ui->balanceLabel->setText("Баланс: " + QString::number(atm.getBalance()) + " руб.");
            ui->operationMessageLabel->setText("Средства сняты");
            ui->amountEdit->clear();
        }
        else {
            ui->operationMessageLabel->setText("Сумма неположительная или превышает баланс");
        }
    }
}

void MainWindow::onHistoryListButtonClicked()
{
    ui->amountEdit->clear();
    ui->operationMessageLabel->clear();
    ui->screenStack->setCurrentWidget(ui->historyListPage);
    ui->historyListWidget->clear();
    if (atm.getHistory().empty()) {
        ui->historyListWidget->addItem("Операций пока нет");
    }
    else {
        for (const auto& entry : atm.getHistory()) {
            ui->historyListWidget->addItem(QString::fromStdString(entry->getDescription()));
        }
    }
}

void MainWindow::onBackToAccPageButtonClicked()
{
    ui->screenStack->setCurrentWidget(ui->accountPage);
}