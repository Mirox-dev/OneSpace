#pragma once

#include <QDate>
#include <QDateTime>
#include <QString>

enum class TaskPriority {
    Low,
    Medium,
    High
};

enum class TaskStatus {
    Active,
    Completed
};

struct Task {
    int id = 0;
    QString title;
    QString description;
    QDateTime createdAt;
    QDate completedAt;
    QDate deadline;
    TaskPriority priority = TaskPriority::Medium;
    TaskStatus status = TaskStatus::Active;
};
