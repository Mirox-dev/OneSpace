#include "TaskManager.h"

#include <algorithm>

TaskManager::TaskManager(AppData &data, QObject *parent)
    : QObject(parent), data_(data)
{
}

const std::vector<Task> &TaskManager::tasks() const
{
    return data_.tasks;
}

int TaskManager::addTask(const Task &task)
{
    Task newTask = task;
    newTask.id = nextId();
    if (!newTask.createdAt.isValid()) {
        newTask.createdAt = QDateTime::currentDateTime();
    }

    data_.tasks.push_back(newTask);
    emit tasksChanged();
    return newTask.id;
}

bool TaskManager::updateTask(const Task &task)
{
    const auto iterator = std::find_if(data_.tasks.begin(), data_.tasks.end(),
                                       [&task](const Task &currentTask) {
                                           return currentTask.id == task.id;
                                       });
    if (iterator == data_.tasks.end()) {
        return false;
    }

    *iterator = task;
    emit tasksChanged();
    return true;
}

bool TaskManager::removeTask(int taskId)
{
    const auto oldSize = data_.tasks.size();
    data_.tasks.erase(std::remove_if(data_.tasks.begin(), data_.tasks.end(),
                                    [taskId](const Task &task) {
                                        return task.id == taskId;
                                    }),
                      data_.tasks.end());

    if (data_.tasks.size() == oldSize) {
        return false;
    }

    emit tasksChanged();
    return true;
}

bool TaskManager::setTaskCompleted(int taskId, bool completed)
{
    const auto iterator = std::find_if(data_.tasks.begin(), data_.tasks.end(),
                                       [taskId](const Task &task) {
                                           return task.id == taskId;
                                       });
    if (iterator == data_.tasks.end()) {
        return false;
    }

    iterator->status = completed ? TaskStatus::Completed : TaskStatus::Active;
    iterator->completedAt = completed ? QDate::currentDate() : QDate();
    emit tasksChanged();
    return true;
}

int TaskManager::nextId() const
{
    int largestId = 0;
    for (const Task &task : data_.tasks) {
        largestId = std::max(largestId, task.id);
    }
    return largestId + 1;
}
