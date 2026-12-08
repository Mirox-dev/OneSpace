#include "DashboardPage.h"

#include "ApplicationController.h"
#include "ProductivityChartWidget.h"

#include <QDate>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QHeaderView>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

#include <algorithm>

namespace {
QFrame *createSummaryCard(const QString &caption, QLabel *&valueLabel,
                          const QString &accentColor, QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName("summaryCard");

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(22, 20, 22, 20);
    layout->setSpacing(12);

    auto *captionLabel = new QLabel(caption, card);
    captionLabel->setObjectName("cardCaption");

    valueLabel = new QLabel(card);
    valueLabel->setObjectName("cardValue");

    auto *line = new QFrame(card);
    line->setFixedHeight(3);
    line->setStyleSheet("background-color: " + accentColor + "; border-radius: 1px;");

    layout->addWidget(captionLabel);
    layout->addWidget(valueLabel);
    layout->addStretch();
    layout->addWidget(line);
    return card;
}

QFrame *createListPanel(const QString &title, QTreeWidget *&tree, QWidget *parent)
{
    auto *panel = new QFrame(parent);
    panel->setObjectName("dashboardPanel");

    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(24, 22, 24, 22);
    layout->setSpacing(12);

    auto *titleLabel = new QLabel(title, panel);
    titleLabel->setObjectName("panelTitle");

    tree = new QTreeWidget(panel);
    tree->setObjectName("dashboardTree");
    tree->setColumnCount(3);
    tree->setHeaderLabels({QStringLiteral("Тип"), QStringLiteral("Название"),
                           QStringLiteral("Время / состояние")});
    tree->setRootIsDecorated(false);
    tree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tree->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    tree->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);

    layout->addWidget(titleLabel);
    layout->addWidget(tree, 1);
    return panel;
}

QFrame *createProductivityPanel(ProductivityChartWidget *&chart, QWidget *parent)
{
    auto *panel = new QFrame(parent);
    panel->setObjectName("dashboardPanel");
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(24, 18, 24, 16);
    layout->setSpacing(6);

    auto *header = new QHBoxLayout;
    auto *title = new QLabel(QStringLiteral("Продуктивность за 7 дней"), panel);
    title->setObjectName("panelTitle");
    auto *legend = new QLabel(
        QStringLiteral("Привычка 1 · задача 1/2/3 · событие 0,5"), panel);
    legend->setObjectName("mutedText");
    header->addWidget(title);
    header->addStretch();
    header->addWidget(legend);

    chart = new ProductivityChartWidget(panel);
    layout->addLayout(header);
    layout->addWidget(chart);
    return panel;
}

QString formatMoney(qint64 amountMinor)
{
    return QStringLiteral("%1 ₽").arg(amountMinor / 100.0, 0, 'f', 2);
}

void addRow(QTreeWidget *tree, const QString &type, const QString &title,
            const QString &state, const QColor &color)
{
    auto *item = new QTreeWidgetItem(tree);
    item->setText(0, type);
    item->setText(1, title);
    item->setText(2, state);
    item->setForeground(0, color);
}
}

DashboardPage::DashboardPage(ApplicationController &controller, QWidget *parent)
    : QWidget(parent), controller_(controller)
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(20);

    auto *cardsLayout = new QGridLayout;
    cardsLayout->setHorizontalSpacing(18);
    cardsLayout->setVerticalSpacing(18);

    cardsLayout->addWidget(createSummaryCard(QStringLiteral("ЗАДАЧИ НА СЕГОДНЯ"),
                                              taskValueLabel_, QStringLiteral("#38a6ff"), this),
                           0, 0);
    cardsLayout->addWidget(createSummaryCard(QStringLiteral("БЛИЖАЙШИЕ СОБЫТИЯ"),
                                              eventValueLabel_, QStringLiteral("#9b6cff"), this),
                           0, 1);
    cardsLayout->addWidget(createSummaryCard(QStringLiteral("ВЫПОЛНЕННЫЕ ПРИВЫЧКИ"),
                                              habitValueLabel_, QStringLiteral("#38d98a"), this),
                           0, 2);
    cardsLayout->addWidget(createSummaryCard(QStringLiteral("ТЕКУЩИЙ БАЛАНС"),
                                              balanceValueLabel_, QStringLiteral("#f4bd50"), this),
                           0, 3);

    auto *panelsLayout = new QGridLayout;
    panelsLayout->setHorizontalSpacing(18);
    panelsLayout->addWidget(createListPanel(QStringLiteral("Сегодня"), todayTree_, this), 0, 0);
    panelsLayout->addWidget(createListPanel(QStringLiteral("Ближайшие 7 дней"), upcomingTree_, this), 0, 1);

    mainLayout->addLayout(cardsLayout);
    mainLayout->addWidget(createProductivityPanel(productivityChart_, this));
    mainLayout->addLayout(panelsLayout, 1);

    connect(&controller_.taskManager(), &TaskManager::tasksChanged,
            this, &DashboardPage::refresh);
    connect(&controller_.eventManager(), &EventManager::eventsChanged,
            this, &DashboardPage::refresh);
    connect(&controller_.habitManager(), &HabitManager::habitsChanged,
            this, &DashboardPage::refresh);
    connect(&controller_.financeManager(), &FinanceManager::transactionsChanged,
            this, &DashboardPage::refresh);

    refresh();
}

void DashboardPage::refresh()
{
    const QDate today = QDate::currentDate();

    const auto &tasks = controller_.taskManager().tasks();
    const int activeToday = static_cast<int>(std::count_if(
        tasks.begin(), tasks.end(), [today](const Task &task) {
            return task.status == TaskStatus::Active && task.deadline == today;
        }));

    const auto &events = controller_.eventManager().events();
    const int upcomingEvents = static_cast<int>(std::count_if(
        events.begin(), events.end(), [today](const Event &event) {
            return event.date >= today && event.date <= today.addDays(7);
        }));

    const auto &habits = controller_.habitManager().habits();
    const int completedHabits = static_cast<int>(std::count_if(
        habits.begin(), habits.end(), [today](const Habit &habit) {
            return habit.createdAt <= today
                   && std::find(habit.completedDates.begin(), habit.completedDates.end(), today)
                   != habit.completedDates.end();
        }));
    const int startedHabits = static_cast<int>(std::count_if(
        habits.begin(), habits.end(), [today](const Habit &habit) {
            return habit.createdAt <= today;
        }));

    const int overdue = static_cast<int>(std::count_if(
        tasks.begin(), tasks.end(), [today](const Task &task) {
            return task.status == TaskStatus::Active && task.deadline.isValid()
                   && task.deadline < today;
        }));
    taskValueLabel_->setText(overdue == 0 ? QString::number(activeToday)
                                         : QStringLiteral("%1 · %2 проср.").arg(activeToday).arg(overdue));
    eventValueLabel_->setText(QString::number(upcomingEvents));
    habitValueLabel_->setText(QStringLiteral("%1 / %2").arg(completedHabits).arg(startedHabits));
    balanceValueLabel_->setText(formatMoney(controller_.financeManager().balanceMinor()));

    QVector<double> productivityPoints;
    QStringList productivityLabels;
    for (int dayOffset = -6; dayOffset <= 0; ++dayOffset) {
        const QDate date = today.addDays(dayOffset);
        double score = 0.0;
        for (const Habit &habit : habits) {
            if (std::find(habit.completedDates.begin(), habit.completedDates.end(), date)
                != habit.completedDates.end()) {
                score += 1.0;
            }
        }
        for (const Task &task : tasks) {
            if (task.completedAt != date) continue;
            if (task.priority == TaskPriority::High) score += 3.0;
            else if (task.priority == TaskPriority::Medium) score += 2.0;
            else score += 1.0;
        }
        for (const Event &event : events) {
            if (event.date == date && event.date <= today) score += 0.5;
        }
        productivityPoints.append(score);
        productivityLabels.append(date.toString(QStringLiteral("dd.MM")));
    }
    productivityChart_->setData(productivityPoints, productivityLabels);

    todayTree_->clear();
    upcomingTree_->clear();
    for (const Event &event : events) {
        if (event.date == today)
            addRow(todayTree_, QStringLiteral("Событие"), event.title,
                   event.time.toString(QStringLiteral("HH:mm")), QColor("#9b6cff"));
        else if (event.date > today && event.date <= today.addDays(7))
            addRow(upcomingTree_, QStringLiteral("Событие"), event.title,
                   event.date.toString(QStringLiteral("dd.MM, HH:mm")), QColor("#9b6cff"));
    }
    for (const Task &task : tasks) {
        if (task.status == TaskStatus::Completed) continue;
        if (task.deadline == today)
            addRow(todayTree_, QStringLiteral("Задача"), task.title,
                   QStringLiteral("Срок сегодня"), QColor("#38a6ff"));
        else if (task.deadline.isValid() && task.deadline < today)
            addRow(upcomingTree_, QStringLiteral("Просрочено"), task.title,
                   task.deadline.toString(QStringLiteral("dd.MM.yyyy")), QColor("#ff6b72"));
        else if (task.deadline > today && task.deadline <= today.addDays(7))
            addRow(upcomingTree_, QStringLiteral("Задача"), task.title,
                   task.deadline.toString(QStringLiteral("dd.MM.yyyy")), QColor("#38a6ff"));
    }
    for (const Habit &habit : habits) {
        if (habit.createdAt > today) continue;
        const bool completed = std::find(habit.completedDates.begin(), habit.completedDates.end(), today)
                               != habit.completedDates.end();
        addRow(todayTree_, QStringLiteral("Привычка"), habit.title,
               completed ? QStringLiteral("Выполнена") : QStringLiteral("Не выполнена"),
               QColor("#38d98a"));
    }
    if (todayTree_->topLevelItemCount() == 0)
        addRow(todayTree_, QStringLiteral("—"), QStringLiteral("На сегодня планов нет"),
               QString(), QColor("#8b919a"));
    if (upcomingTree_->topLevelItemCount() == 0)
        addRow(upcomingTree_, QStringLiteral("—"), QStringLiteral("На ближайшие дни планов нет"),
               QString(), QColor("#8b919a"));
}
