#pragma once

#include <QDate>
#include <QWidget>

class ApplicationController;
class QLabel;
class PlannerCalendarWidget;
class QPushButton;
class QTreeWidget;
struct Event;

// Экран календаря и событий.
class CalendarPage : public QWidget
{
    Q_OBJECT

public:
    explicit CalendarPage(ApplicationController &controller, QWidget *parent = nullptr);

public slots:
    void addEvent();
    void addSuggestedEvent(const Event &suggested);

signals:
    void addTaskRequested(const QDate &date);

private slots:
    void refresh();
    void editSelectedEvent();
    void removeSelectedEvent();
    void performSelectedAction();
    void updateButtons();

private:
    int selectedEventId() const;

    ApplicationController &controller_;
    PlannerCalendarWidget *calendar_ = nullptr;
    QTreeWidget *eventTree_ = nullptr;
    QLabel *emptyLabel_ = nullptr;
    QPushButton *editButton_ = nullptr;
    QPushButton *actionButton_ = nullptr;
    QPushButton *deleteButton_ = nullptr;
};
