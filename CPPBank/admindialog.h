#ifndef ADMINDIALOG_H
#define ADMINDIALOG_H

#include <QDialog>
#include "database.h"

namespace Ui {
class AdminDialog;
}

class AdminDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AdminDialog(Database& database, QWidget *parent = nullptr);
    ~AdminDialog();

private:
    Ui::AdminDialog *ui;
    Database& database;

    void loadClients();
    void createClient();
    void changePin();
    void unblockClient();
    void updateBlockStatuses();
};

#endif // ADMINDIALOG_H
