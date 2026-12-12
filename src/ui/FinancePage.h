#pragma once

#include <QWidget>

struct Transaction;
class ApplicationController;
class QLabel;
class QPushButton;
class QTreeWidget;

// Экран финансовых операций и статистики.
class FinancePage : public QWidget
{
    Q_OBJECT

public:
    void suggest(Transaction value);
    explicit FinancePage(ApplicationController &controller, QWidget *parent = nullptr);

public slots:
    void addTransaction();

private slots:
    void refresh();
    void editSelectedTransaction();
    void removeSelectedTransaction();
    void updateButtons();

private:
    int selectedTransactionId() const;
    ApplicationController &controller_;
    QLabel *balanceLabel_ = nullptr;
    QLabel *incomeLabel_ = nullptr;
    QLabel *expenseLabel_ = nullptr;
    QLabel *emptyLabel_ = nullptr;
    QTreeWidget *transactionTree_ = nullptr;
    QPushButton *editButton_ = nullptr;
    QPushButton *deleteButton_ = nullptr;
};
