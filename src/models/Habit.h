#pragma once

#include <QDate>
#include <QString>

#include <vector>

struct Habit {
    int id = 0;
    QString title;
    QString description;
    QDate createdAt;
    std::vector<QDate> completedDates;
};
