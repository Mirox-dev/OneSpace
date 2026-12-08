#include "ApplicationController.h"

#include <QDir>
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
    canSave_ = storage_.load(dataFilePath_, data_, startupError_);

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
