#pragma once

#include <QDate>
#include <QString>
#include <QTime>

struct Event {
    int id = 0;
    QString title;
    QDate date;
    QTime time;
    QString description;
};
