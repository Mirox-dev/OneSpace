#pragma once

#include "models/AppData.h"

#include <QObject>

// Управляет задачами и скрывает операции с контейнером от интерфейса.
class TaskManager : public QObject
{
    Q_OBJECT

public:
    explicit TaskManager(AppData &data, QObject *parent = nullptr);

    const std::vector<Task> &tasks() const;
    int addTask(const Task &task);
    bool updateTask(const Task &task);
    bool removeTask(int taskId);
    bool setTaskCompleted(int taskId, bool completed);

signals:
    void tasksChanged();

private:
    int nextId() const;

    AppData &data_;
};
