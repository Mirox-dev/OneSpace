#include "CommandParser.h"

#include "FinanceManager.h"
#include "TaskManager.h"

#include <QDate>
#include <QRegularExpression>

CommandParser::CommandParser(TaskManager &taskManager, FinanceManager &financeManager)
    : taskManager_(taskManager), financeManager_(financeManager)
{
}

QString CommandParser::execute(const QString &command)
{
    const QString text = command.trimmed();
    if (text.startsWith(QStringLiteral("задача "), Qt::CaseInsensitive)) {
        const QString title = text.mid(7).trimmed();
        if (title.isEmpty()) {
            return QStringLiteral("После слова «задача» укажите название.");
        }
        Task task;
        task.title = title;
        taskManager_.addTask(task);
        return QStringLiteral("Задача добавлена.");
    }

    const QStringList parts = text.split(' ', Qt::SkipEmptyParts);
    if (parts.size() >= 3
        && (parts.first().compare(QStringLiteral("доход"), Qt::CaseInsensitive) == 0
            || parts.first().compare(QStringLiteral("расход"), Qt::CaseInsensitive) == 0)) {
        qint64 amountMinor = 0;
        if (!parseAmount(parts.at(1), amountMinor)) {
            return QStringLiteral("Сумма должна быть положительным числом, например 1500 или 99,50.");
        }
        Transaction transaction;
        transaction.type = parts.first().compare(QStringLiteral("доход"), Qt::CaseInsensitive) == 0
                               ? TransactionType::Income
                               : TransactionType::Expense;
        transaction.amountMinor = amountMinor;
        transaction.category = parts.mid(2).join(' ');
        transaction.date = QDate::currentDate();
        financeManager_.addTransaction(transaction);
        return QStringLiteral("Финансовая операция добавлена.");
    }

    return QStringLiteral("Неизвестная команда. Примеры: «задача Купить продукты», «расход 500 Еда».");
}

bool CommandParser::parseAmount(const QString &text, qint64 &amountMinor) const
{
    static const QRegularExpression expression(QStringLiteral("^(\\d+)(?:[.,](\\d{1,2}))?$"));
    const QRegularExpressionMatch match = expression.match(text);
    if (!match.hasMatch()) {
        return false;
    }
    const qint64 rubles = match.captured(1).toLongLong();
    QString kopecksText = match.captured(2);
    if (kopecksText.size() == 1) {
        kopecksText += '0';
    }
    const qint64 kopecks = kopecksText.isEmpty() ? 0 : kopecksText.toLongLong();
    amountMinor = rubles * 100 + kopecks;
    return amountMinor > 0;
}
