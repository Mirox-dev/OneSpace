#pragma once

#include "Event.h"
#include "Habit.h"
#include "Task.h"
#include "Transaction.h"

#include <vector>

// Общее состояние приложения. Менеджеры изменяют только свой раздел данных.
struct AppData {
    std::vector<Task> tasks;
    std::vector<Event> events;
    std::vector<Habit> habits;
    std::vector<Transaction> transactions;
};
