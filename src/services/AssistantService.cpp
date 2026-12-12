#include "AssistantService.h"
#include "ApplicationController.h"
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QTimer>

void AssistantService::run(ApplicationController &controller, const QString &text)
{
    QJsonArray tasks;
    for (const Task &task : controller.taskManager().tasks()) {

        tasks.append(QJsonObject{{"doneDate", task.completedAt.toString(Qt::ISODate)},{QStringLiteral("title"), task.title},
                                 {QStringLiteral("deadline"), task.deadline.toString(Qt::ISODate)},
                                 {QStringLiteral("priority"), static_cast<int>(task.priority)},
                                 {QStringLiteral("completed"), task.status == TaskStatus::Completed}});
    }
    QJsonArray events;
    for (const Event &event : controller.eventManager().events()) {

        events.append(QJsonObject{{QStringLiteral("title"), event.title},
                                  {QStringLiteral("date"), event.date.toString(Qt::ISODate)},
                                  {QStringLiteral("time"), event.time.toString(QStringLiteral("HH:mm"))}});
    }
    QJsonArray habits;
    for (const Habit &habit : controller.habitManager().habits()) {
        QJsonArray days;
        for (const auto &day : habit.completedDates) days.append(day.toString(Qt::ISODate));
        habits.append(QJsonObject{{"title", habit.title}, {"start", habit.createdAt.toString(Qt::ISODate)},
                                  {"days", days}});
    }
    QJsonArray transactions;
    for (const auto &item : controller.financeManager().transactions()) {
        transactions.append(QJsonObject{{"amount", QString::number(item.amountMinor)},
                                        {"income", item.type == TransactionType::Income},
                                        {"category", item.category}, {"date", item.date.toString(Qt::ISODate)}});
    }
    QJsonObject context{{"transactions", transactions}, {"habits", habits}, {"tasks", tasks}, {"events", events}};
    QJsonObject input{{"text", text}, {"today", QDate::currentDate().toString(Qt::ISODate)}, {"context", context}};
    auto *process = new QProcess(this);
    connect(process, &QProcess::started, this, [process, input]() {
        process->write(QJsonDocument(input).toJson(QJsonDocument::Compact));
        process->closeWriteChannel();
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart) return;
        process->deleteLater();
        emit finished({{"error", QStringLiteral("Не удалось запустить Python 3.")}});
    });
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, process](int code, QProcess::ExitStatus status) {
        auto result = QJsonDocument::fromJson(process->readAllStandardOutput()).object();
        if (process->property("timedOut").toBool())
            result = {{"error", QStringLiteral("Время ожидания истекло. Повторите запрос.")}};
        else if (code || status != QProcess::NormalExit || result.isEmpty())
            result = {{"error", QStringLiteral("Проверьте Python 3 и файл assistant.py рядом с приложением.")}};
        process->deleteLater();
        emit finished(result);
    });
    QTimer::singleShot(50000, process, [process]() {
        if (process->state() != QProcess::NotRunning) {
            process->setProperty("timedOut", true);
            process->kill();
        }
    });
    process->start(QStringLiteral("python3"), {QCoreApplication::applicationDirPath() + "/assistant.py"});
}
