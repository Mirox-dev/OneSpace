#include "ApplicationController.h"

#include <QDir>
#include <QCoreApplication>
#include <QFileInfo>
#include <QStandardPaths>

ApplicationController::ApplicationController(QObject *parent)
    : QObject(parent),
      taskManager_(data_, this),
      eventManager_(data_, this),
      habitManager_(data_, this),
      financeManager_(data_, this)
{
    const QString dataDirectory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dataDirectory.isEmpty() || !QDir().mkpath(dataDirectory)) {
        startupError_ = QStringLiteral("Не удалось создать папку для данных.");
        canSave_ = false;
        return;
    }
    dataFilePath_ = dataDirectory + QStringLiteral("/onespace.json");
    if (QCoreApplication::arguments().contains("--demo") && !QFileInfo::exists(dataFilePath_)) {
        canSave_ = storage_.load(QStringLiteral(":/demo/week.json"), data_, startupError_);
        if (canSave_) {
            // 8 декабря — последний день заполненной недели в примере.
            const auto offset = QDate(2026, 12, 8).daysTo(QDate::currentDate());
            for (auto &task : data_.tasks) {
                task.createdAt = task.createdAt.addDays(offset);
                task.deadline = task.deadline.addDays(offset);
                task.completedAt = task.completedAt.addDays(offset);
            }
            for (auto &event : data_.events) event.date = event.date.addDays(offset);
            for (auto &habit : data_.habits) {
                habit.createdAt = habit.createdAt.addDays(offset);
                for (auto &day : habit.completedDates) day = day.addDays(offset);
            }
            for (auto &item : data_.transactions) item.date = item.date.addDays(offset);
            canSave_ = storage_.save(dataFilePath_, data_, startupError_);
        }
    } else {
        canSave_ = storage_.load(dataFilePath_, data_, startupError_);
    }

    connect(&taskManager_, &TaskManager::tasksChanged, this, &ApplicationController::saveData);
    connect(&eventManager_, &EventManager::eventsChanged, this, &ApplicationController::saveData);
    connect(&habitManager_, &HabitManager::habitsChanged, this, &ApplicationController::saveData);
    connect(&financeManager_, &FinanceManager::transactionsChanged, this, &ApplicationController::saveData);
}

TaskManager &ApplicationController::taskManager()
{
    return taskManager_;
}

EventManager &ApplicationController::eventManager()
{
    return eventManager_;
}

HabitManager &ApplicationController::habitManager()
{
    return habitManager_;
}

FinanceManager &ApplicationController::financeManager()
{
    return financeManager_;
}

QString ApplicationController::startupError() const
{
    return startupError_;
}

QString ApplicationController::dataFilePath() const
{
    return dataFilePath_;
}

void ApplicationController::saveData()
{
    if (!canSave_) {
        emit storageError(QStringLiteral("Сохранение отключено: файл данных не удалось загрузить. "
                                         "Исправьте файл и перезапустите приложение."));
        return;
    }
    QString errorText;
    if (!storage_.save(dataFilePath_, data_, errorText)) {
        emit storageError(errorText);
    }
}
