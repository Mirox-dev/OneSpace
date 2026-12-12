#pragma once

#include <QDate>
#include <QWidget>

class ApplicationController;
class QLabel;
class QLineEdit;
class QPushButton;
class QTreeWidget;
struct Task;

// Экран создания, поиска и просмотра задач.
class TasksPage : public QWidget
{
    Q_OBJECT

public:
    explicit TasksPage(ApplicationController &controller, QWidget *parent = nullptr);

public slots:
    void addTask();
    void addTaskForDate(const QDate &date);
    void addSuggestedTask(const Task &suggestion);

private slots:
    void refresh();
    void editSelectedTask();
    void toggleSelectedTask();
    void removeSelectedTask();
    void updateButtons();

private:
    int selectedTaskId() const;

    ApplicationController &controller_;
    QLineEdit *searchInput_ = nullptr;
    QTreeWidget *taskTree_ = nullptr;
    QLabel *emptyLabel_ = nullptr;
    QPushButton *editButton_ = nullptr;
    QPushButton *completeButton_ = nullptr;
    QPushButton *deleteButton_ = nullptr;
};
