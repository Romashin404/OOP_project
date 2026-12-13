#include "admindialog.h"
#include "ui_admindialog.h"
#include "pintohash.h"
#include <QDateTime>
#include <QHeaderView>
#include <QInputDialog>
#include <QRegularExpression>
#include <QTimer>
#include <stdexcept>

namespace {
bool isPin(const QString& pin) {
    return QRegularExpression("^[0-9]{4}$").match(pin).hasMatch();
}
}

AdminDialog::AdminDialog(Database& database, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::AdminDialog)
    , database(database)
{
    ui->setupUi(this);
    ui->clientsTableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    connect(ui->createClientButton, &QPushButton::clicked, this, &AdminDialog::createClient);
    connect(ui->changePinButton, &QPushButton::clicked, this, &AdminDialog::changePin);
    connect(ui->unblockClientButton, &QPushButton::clicked, this, &AdminDialog::unblockClient);
    auto timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &AdminDialog::updateBlockStatuses);
    timer->start(1000);
    loadClients();
}

AdminDialog::~AdminDialog()
{
    delete ui;
}

void AdminDialog::loadClients() {
    try {
        const auto clients = database.loadAccounts();
        auto table = ui->clientsTableWidget;
        table->setRowCount(0);
        for (const auto& client : clients) {
            int row = table->rowCount();
            table->insertRow(row);
            auto holder = new QTableWidgetItem(QString::fromStdString(client.holder));
            holder->setData(Qt::UserRole, QVariant::fromValue<qlonglong>(client.id));
            table->setItem(row, 0, holder);
            table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(client.cardNumber)));
            table->setItem(row, 2, new QTableWidgetItem(QString::number(client.balance)));
            auto status = new QTableWidgetItem;
            status->setData(Qt::UserRole, client.blocked);
            table->setItem(row, 3, status);
        }
        updateBlockStatuses();
    }
    catch (const std::runtime_error&) {
        ui->clientsTableWidget->setRowCount(0);
        ui->adminMessageLabel->setText("Не удалось загрузить клиентов. Закройте и откройте панель повторно.");
    }
}

void AdminDialog::updateBlockStatuses() {
    const auto now = QDateTime::currentSecsSinceEpoch();
    for (int row = 0; row < ui->clientsTableWidget->rowCount(); ++row) {
        auto item = ui->clientsTableWidget->item(row, 3);
        const auto until = item->data(Qt::UserRole).toLongLong();
        item->setText(until > now ? "Заблокирован" : "Нет");
    }
}

void AdminDialog::createClient() {
    bool ok = false;
    QString holder = QInputDialog::getText(this, "Создать клиента", "ФИО:", QLineEdit::Normal, "", &ok).trimmed();
    if (!ok) return;
    if (holder.isEmpty()) {
        ui->adminMessageLabel->setText("Введите ФИО клиента");
        return;
    }
    QString number = QInputDialog::getText(this, "Создать клиента", "Номер карты — 16 цифр:", QLineEdit::Normal, "", &ok).trimmed();
    if (!ok) return;
    if (!QRegularExpression("^[0-9]{16}$").match(number).hasMatch()) {
        ui->adminMessageLabel->setText("Номер карты должен содержать 16 цифр");
        return;
    }
    QString pin = QInputDialog::getText(this, "Создать клиента", "PIN — 4 цифры:", QLineEdit::Password, "", &ok);
    if (!ok) return;
    if (!isPin(pin)) {
        ui->adminMessageLabel->setText("PIN должен содержать 4 цифры");
        return;
    }
    try {
        if (database.accountExists(number)) {
            ui->adminMessageLabel->setText("Карта с таким номером уже существует");
            return;
        }
        QString hash = QString::fromStdString(PinToHash::hashPIN(pin.toStdString()));
        if (!database.createAccount(holder, number, hash)) {
            throw std::runtime_error("Не удалось создать клиента");
        }
        ui->adminMessageLabel->setText("Клиент создан");
        loadClients();
    }
    catch (const std::runtime_error&) {
        ui->adminMessageLabel->setText("Не удалось создать клиента");
    }
}

void AdminDialog::changePin() {
    int row = ui->clientsTableWidget->currentRow();
    if (row < 0) {
        ui->adminMessageLabel->setText("Выберите клиента в таблице");
        return;
    }
    const auto id = ui->clientsTableWidget->item(row, 0)->data(Qt::UserRole).toLongLong();
    bool ok = false;
    QString pin = QInputDialog::getText(this, "Изменить PIN", "Новый PIN — 4 цифры:", QLineEdit::Password, "", &ok);
    if (!ok) return;
    if (!isPin(pin)) {
        ui->adminMessageLabel->setText("PIN должен содержать 4 цифры");
        return;
    }
    try {
        database.updatePinHash(id, QString::fromStdString(PinToHash::hashPIN(pin.toStdString())));
        ui->adminMessageLabel->setText("PIN изменён. Текущая блокировка сохранена.");
    }
    catch (const std::runtime_error&) {
        ui->adminMessageLabel->setText("Не удалось изменить PIN");
    }
}

void AdminDialog::unblockClient() {
    int row = ui->clientsTableWidget->currentRow();
    if (row < 0) {
        ui->adminMessageLabel->setText("Выберите клиента в таблице");
        return;
    }
    const auto id = ui->clientsTableWidget->item(row, 0)->data(Qt::UserRole).toLongLong();
    try {
        database.updateLoginAttempts(id, 0, 0);
        ui->adminMessageLabel->setText("Блокировка и счётчик неверных попыток сброшены");
        loadClients();
    }
    catch (const std::runtime_error&) {
        ui->adminMessageLabel->setText("Не удалось снять блокировку");
    }
}
