#pragma once

#include "models/AppData.h"

#include <QObject>

// Управляет привычками и ежедневными отметками выполнения.
class HabitManager : public QObject
{
    Q_OBJECT

public:
    explicit HabitManager(AppData &data, QObject *parent = nullptr);

    const std::vector<Habit> &habits() const;
    int addHabit(const Habit &habit);
    bool updateHabit(const Habit &habit);
    bool removeHabit(int habitId);
    bool setCompleted(int habitId, const QDate &date, bool completed);

signals:
    void habitsChanged();

private:
    int nextId() const;

    AppData &data_;
};
