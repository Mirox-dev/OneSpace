#pragma once

#include "models/AppData.h"

#include <QObject>

// Управляет календарными событиями.
class EventManager : public QObject
{
    Q_OBJECT

public:
    explicit EventManager(AppData &data, QObject *parent = nullptr);

    const std::vector<Event> &events() const;
    int addEvent(const Event &event);
    bool updateEvent(const Event &event);
    bool removeEvent(int eventId);

signals:
    void eventsChanged();

private:
    int nextId() const;

    AppData &data_;
};
