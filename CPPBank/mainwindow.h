#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "bankaccount.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onLoginButtonClicked();
    void onLogoutButtonClicked();
    void onDepositButtonClicked();
    void onWithdrawButtonClicked();
    void onHistoryListButtonClicked();
    void onBackToAccPageButtonClicked();

private:
    Ui::MainWindow *ui;
    BankAccount user{"Michail Ovsyannikov", "1234567891234567", "1234"};
};
#endif // MAINWINDOW_H
