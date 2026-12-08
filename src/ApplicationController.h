#pragma once

#include "models/AppData.h"
#include "services/EventManager.h"
#include "services/FinanceManager.h"
#include "services/HabitManager.h"
#include "services/TaskManager.h"
#include "services/DataStorage.h"

#include <QObject>

// Создаёт общее состояние и предоставляет интерфейсу менеджеры приложения.
class ApplicationController : public QObject
{
    Q_OBJECT

public:
    explicit ApplicationController(QObject *parent = nullptr);

    TaskManager &taskManager();
    EventManager &eventManager();
    HabitManager &habitManager();
    FinanceManager &financeManager();
    QString startupError() const;
    QString dataFilePath() const;

signals:
    void storageError(const QString &message);

private slots:
    void saveData();

private:
    AppData data_;
    DataStorage storage_;
    QString dataFilePath_;
    QString startupError_;
    bool canSave_ = true;
    TaskManager taskManager_;
    EventManager eventManager_;
    HabitManager habitManager_;
    FinanceManager financeManager_;
};
