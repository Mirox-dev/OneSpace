#pragma once

#include "models/AppData.h"

#include <QObject>

// Управляет доходами, расходами и расчётом текущего баланса.
class FinanceManager : public QObject
{
    Q_OBJECT

public:
    explicit FinanceManager(AppData &data, QObject *parent = nullptr);

    const std::vector<Transaction> &transactions() const;
    int addTransaction(const Transaction &transaction);
    bool updateTransaction(const Transaction &transaction);
    bool removeTransaction(int transactionId);
    qint64 balanceMinor() const;

signals:
    void transactionsChanged();

private:
    int nextId() const;

    AppData &data_;
};
