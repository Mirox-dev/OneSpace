#include "EventManager.h"

#include <algorithm>

EventManager::EventManager(AppData &data, QObject *parent)
    : QObject(parent), data_(data)
{
}

const std::vector<Event> &EventManager::events() const
{
    return data_.events;
}

int EventManager::addEvent(const Event &event)
{
    Event newEvent = event;
    newEvent.id = nextId();
    data_.events.push_back(newEvent);
    emit eventsChanged();
    return newEvent.id;
}

bool EventManager::updateEvent(const Event &event)
{
    const auto iterator = std::find_if(data_.events.begin(), data_.events.end(),
                                       [&event](const Event &currentEvent) {
                                           return currentEvent.id == event.id;
                                       });
    if (iterator == data_.events.end()) {
        return false;
    }

    *iterator = event;
    emit eventsChanged();
    return true;
}

bool EventManager::removeEvent(int eventId)
{
    const auto oldSize = data_.events.size();
    data_.events.erase(std::remove_if(data_.events.begin(), data_.events.end(),
                                     [eventId](const Event &event) {
                                         return event.id == eventId;
                                     }),
                       data_.events.end());

    if (data_.events.size() == oldSize) {
        return false;
    }

    emit eventsChanged();
    return true;
}

int EventManager::nextId() const
{
    int largestId = 0;
    for (const Event &event : data_.events) {
        largestId = std::max(largestId, event.id);
    }
    return largestId + 1;
}
