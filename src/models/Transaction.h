#pragma once

#include <QDate>
#include <QString>
#include <QtGlobal>

enum class TransactionType {
    Income,
    Expense
};

struct Transaction {
    int id = 0;
    TransactionType type = TransactionType::Expense;
    qint64 amountMinor = 0;
    QString category;
    QDate date;
    QString comment;
};
