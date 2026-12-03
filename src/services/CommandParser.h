#pragma once

#include <QString>

class FinanceManager;
class TaskManager;

// Разбирает короткие текстовые команды и вызывает обычные менеджеры приложения.
class CommandParser
{
public:
    CommandParser(TaskManager &taskManager, FinanceManager &financeManager);
    QString execute(const QString &command);

private:
    bool parseAmount(const QString &text, qint64 &amountMinor) const;

    TaskManager &taskManager_;
    FinanceManager &financeManager_;
};
