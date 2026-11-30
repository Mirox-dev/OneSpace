#include "HabitManager.h"

#include <algorithm>

HabitManager::HabitManager(AppData &data, QObject *parent)
    : QObject(parent), data_(data)
{
}

const std::vector<Habit> &HabitManager::habits() const
{
    return data_.habits;
}

int HabitManager::addHabit(const Habit &habit)
{
    Habit newHabit = habit;
    newHabit.id = nextId();
    if (!newHabit.createdAt.isValid()) {
        newHabit.createdAt = QDate::currentDate();
    }

    data_.habits.push_back(newHabit);
    emit habitsChanged();
    return newHabit.id;
}

bool HabitManager::updateHabit(const Habit &habit)
{
    const auto iterator = std::find_if(data_.habits.begin(), data_.habits.end(),
                                       [&habit](const Habit &currentHabit) {
                                           return currentHabit.id == habit.id;
                                       });
    if (iterator == data_.habits.end()) {
        return false;
    }

    *iterator = habit;
    emit habitsChanged();
    return true;
}

bool HabitManager::removeHabit(int habitId)
{
    const auto oldSize = data_.habits.size();
    data_.habits.erase(std::remove_if(data_.habits.begin(), data_.habits.end(),
                                     [habitId](const Habit &habit) {
                                         return habit.id == habitId;
                                     }),
                       data_.habits.end());

    if (data_.habits.size() == oldSize) {
        return false;
    }

    emit habitsChanged();
    return true;
}

bool HabitManager::setCompleted(int habitId, const QDate &date, bool completed)
{
    const auto habitIterator = std::find_if(data_.habits.begin(), data_.habits.end(),
                                            [habitId](const Habit &habit) {
                                                return habit.id == habitId;
                                            });
    if (habitIterator == data_.habits.end()) {
        return false;
    }

    auto &dates = habitIterator->completedDates;
    const auto dateIterator = std::find(dates.begin(), dates.end(), date);

    if (completed && dateIterator == dates.end()) {
        dates.push_back(date);
    } else if (!completed && dateIterator != dates.end()) {
        dates.erase(dateIterator);
    }

    emit habitsChanged();
    return true;
}

int HabitManager::nextId() const
{
    int largestId = 0;
    for (const Habit &habit : data_.habits) {
        largestId = std::max(largestId, habit.id);
    }
    return largestId + 1;
}
