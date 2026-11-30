#include "FinanceManager.h"

#include <algorithm>

FinanceManager::FinanceManager(AppData &data, QObject *parent)
    : QObject(parent), data_(data)
{
}

const std::vector<Transaction> &FinanceManager::transactions() const
{
    return data_.transactions;
}

int FinanceManager::addTransaction(const Transaction &transaction)
{
    Transaction newTransaction = transaction;
    newTransaction.id = nextId();
    data_.transactions.push_back(newTransaction);
    emit transactionsChanged();
    return newTransaction.id;
}

bool FinanceManager::updateTransaction(const Transaction &transaction)
{
    const auto iterator = std::find_if(data_.transactions.begin(), data_.transactions.end(),
                                       [&transaction](const Transaction &currentTransaction) {
                                           return currentTransaction.id == transaction.id;
                                       });
    if (iterator == data_.transactions.end()) {
        return false;
    }

    *iterator = transaction;
    emit transactionsChanged();
    return true;
}

bool FinanceManager::removeTransaction(int transactionId)
{
    const auto oldSize = data_.transactions.size();
    data_.transactions.erase(std::remove_if(data_.transactions.begin(), data_.transactions.end(),
                                           [transactionId](const Transaction &transaction) {
                                               return transaction.id == transactionId;
                                           }),
                             data_.transactions.end());

    if (data_.transactions.size() == oldSize) {
        return false;
    }

    emit transactionsChanged();
    return true;
}

qint64 FinanceManager::balanceMinor() const
{
    qint64 balance = 0;
    for (const Transaction &transaction : data_.transactions) {
        if (transaction.type == TransactionType::Income) {
            balance += transaction.amountMinor;
        } else {
            balance -= transaction.amountMinor;
        }
    }
    return balance;
}

int FinanceManager::nextId() const
{
    int largestId = 0;
    for (const Transaction &transaction : data_.transactions) {
        largestId = std::max(largestId, transaction.id);
    }
    return largestId + 1;
}
