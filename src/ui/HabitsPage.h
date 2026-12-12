#pragma once

#include <QDate>
#include <QWidget>

struct Habit;
class ApplicationController;
class HabitGridWidget;
class QLabel;
class QListWidget;
class QPushButton;

// Экран привычек и истории выполнения.
class HabitsPage : public QWidget
{
    Q_OBJECT

public:
    void suggest(Habit value);
    explicit HabitsPage(ApplicationController &controller, QWidget *parent = nullptr);

private slots:
    void refresh();
    void addHabit();
    void editSelectedHabit();
    void removeSelectedHabit();
    void toggleDate(const QDate &date);
    void updateSelection();

private:
    int selectedHabitId() const;
    ApplicationController &controller_;
    QListWidget *habitList_ = nullptr;
    QLabel *descriptionLabel_ = nullptr;
    HabitGridWidget *grid_ = nullptr;
    QPushButton *editButton_ = nullptr;
    QPushButton *deleteButton_ = nullptr;
};
