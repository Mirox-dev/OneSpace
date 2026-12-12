#pragma once

#include <QMainWindow>

#include "services/CommandParser.h"

#include <vector>

class ApplicationController;
class QPlainTextEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class TasksPage;
class CalendarPage;

// Главное окно отвечает только за компоновку и переключение страниц.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(ApplicationController &controller, QWidget *parent = nullptr);

private:
    void createInterface();
    void applyStyle();
    QPushButton *createNavigationButton(const QString &text, int pageIndex);
    void selectPage(int pageIndex);
    void executeCommand();
    void startAssistant(const QString &text);

    ApplicationController &controller_;
    CommandParser commandParser_;
    QLabel *sectionTitleLabel_ = nullptr;
    QStackedWidget *pageStack_ = nullptr;
    QLineEdit *commandInput_ = nullptr;
    QPlainTextEdit *answer = nullptr;
    QLabel *commandResultLabel_ = nullptr;
    TasksPage *tasksPage_ = nullptr;
    CalendarPage *calendarPage_ = nullptr;
    std::vector<QPushButton *> navigationButtons_;
    QStringList pageTitles_;
};
