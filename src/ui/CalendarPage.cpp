#include "CalendarPage.h"

#include "ApplicationController.h"
#include "PlannerCalendarWidget.h"

#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTextEdit>
#include <QTimeEdit>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>
#include <QSet>
#include <algorithm>

namespace {
enum ItemKind {
    EventItem = 1,
    TaskItem = 2,
    HabitItem = 3
};

QString priorityText(TaskPriority priority)
{
    if (priority == TaskPriority::High) return QStringLiteral("Высокий приоритет");
    if (priority == TaskPriority::Low) return QStringLiteral("Низкий приоритет");
    return QStringLiteral("Средний приоритет");
}

bool showEventDialog(Event &event, const QString &title, QWidget *parent)
{
    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.setMinimumWidth(420);
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    auto *titleInput = new QLineEdit(event.title, &dialog);
    auto *dateInput = new QDateEdit(event.date.isValid() ? event.date : QDate::currentDate(), &dialog);
    dateInput->setCalendarPopup(true);
    dateInput->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    auto *timeInput = new QTimeEdit(event.time.isValid() ? event.time : QTime::currentTime(), &dialog);
    timeInput->setDisplayFormat(QStringLiteral("HH:mm"));
    auto *descriptionInput = new QTextEdit(&dialog);
    descriptionInput->setPlainText(event.description);
    descriptionInput->setMaximumHeight(90);
    form->addRow(QStringLiteral("Название:"), titleInput);
    form->addRow(QStringLiteral("Дата:"), dateInput);
    form->addRow(QStringLiteral("Время:"), timeInput);
    form->addRow(QStringLiteral("Описание:"), descriptionInput);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Сохранить"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Отмена"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addLayout(form);
    layout->addWidget(buttons);

    while (dialog.exec() == QDialog::Accepted) {
        if (titleInput->text().trimmed().isEmpty()) {
            QMessageBox::warning(&dialog, QStringLiteral("Проверьте данные"),
                                 QStringLiteral("Введите название события."));
            continue;
        }
        event.title = titleInput->text().trimmed();
        event.date = dateInput->date();
        event.time = timeInput->time();
        event.description = descriptionInput->toPlainText().trimmed();
        return true;
    }
    return false;
}
}

CalendarPage::CalendarPage(ApplicationController &controller, QWidget *parent)
    : QWidget(parent), controller_(controller)
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(18);

    calendar_ = new PlannerCalendarWidget(this);

    auto *panel = new QFrame(this);
    panel->setObjectName("contentPanel");
    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(22, 18, 22, 18);
    panelLayout->setSpacing(12);
    auto *title = new QLabel(QStringLiteral("Планы выбранного дня"), panel);
    title->setObjectName("panelTitle");
    eventTree_ = new QTreeWidget(panel);
    eventTree_->setColumnCount(4);
    eventTree_->setHeaderLabels({QStringLiteral("Тип"), QStringLiteral("Название"),
                                 QStringLiteral("Время / состояние"), QStringLiteral("Подробности")});
    eventTree_->setRootIsDecorated(false);
    eventTree_->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    eventTree_->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    eventTree_->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    eventTree_->header()->setSectionResizeMode(3, QHeaderView::Stretch);
    emptyLabel_ = new QLabel(QStringLiteral("На этот день пока ничего не запланировано."), panel);
    emptyLabel_->setObjectName("mutedText");
    emptyLabel_->setAlignment(Qt::AlignCenter);
    auto *legend = new QLabel(
        QStringLiteral("● <font color='#9b6cff'>события</font>&nbsp;&nbsp; "
                       "● <font color='#38a6ff'>сроки задач</font>&nbsp;&nbsp; "
                       "● <font color='#38d98a'>отметки привычек</font>"), panel);
    legend->setObjectName("mutedText");
    auto *addEventButton = new QPushButton(QStringLiteral("+ Событие"), panel);
    addEventButton->setObjectName("primaryButton");
    auto *addTaskButton = new QPushButton(QStringLiteral("+ Задача"), panel);
    editButton_ = new QPushButton(QStringLiteral("Изменить событие"), panel);
    actionButton_ = new QPushButton(QStringLiteral("Выполнить"), panel);
    deleteButton_ = new QPushButton(QStringLiteral("Удалить событие"), panel);
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(addEventButton);
    buttons->addWidget(addTaskButton);
    buttons->addStretch();
    buttons->addWidget(editButton_);
    buttons->addWidget(actionButton_);
    buttons->addWidget(deleteButton_);
    panelLayout->addWidget(title);
    panelLayout->addWidget(legend);
    panelLayout->addWidget(eventTree_, 1);
    panelLayout->addWidget(emptyLabel_, 1);
    panelLayout->addLayout(buttons);

    layout->addWidget(calendar_, 2);
    layout->addWidget(panel, 3);

    connect(calendar_, &QCalendarWidget::selectionChanged, this, &CalendarPage::refresh);
    connect(addEventButton, &QPushButton::clicked, this, &CalendarPage::addEvent);
    connect(addTaskButton, &QPushButton::clicked, this, [this]() {
        emit addTaskRequested(calendar_->selectedDate());
    });
    connect(editButton_, &QPushButton::clicked, this, &CalendarPage::editSelectedEvent);
    connect(actionButton_, &QPushButton::clicked, this, &CalendarPage::performSelectedAction);
    connect(deleteButton_, &QPushButton::clicked, this, &CalendarPage::removeSelectedEvent);
    connect(eventTree_, &QTreeWidget::itemSelectionChanged, this, &CalendarPage::updateButtons);
    connect(eventTree_, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem *item, int) {
        if (item->data(0, Qt::UserRole + 1).toInt() == EventItem) editSelectedEvent();
        else performSelectedAction();
    });
    connect(&controller_.eventManager(), &EventManager::eventsChanged,
            this, &CalendarPage::refresh);
    connect(&controller_.taskManager(), &TaskManager::tasksChanged,
            this, &CalendarPage::refresh);
    connect(&controller_.habitManager(), &HabitManager::habitsChanged,
            this, &CalendarPage::refresh);
    refresh();
}

void CalendarPage::refresh()
{
    const QTreeWidgetItem *previousItem = eventTree_->currentItem();
    const int previousId = previousItem == nullptr ? -1 : previousItem->data(0, Qt::UserRole).toInt();
    const int previousKind = previousItem == nullptr ? 0 : previousItem->data(0, Qt::UserRole + 1).toInt();
    eventTree_->clear();

    QSet<QDate> eventDates;
    QSet<QDate> taskDates;
    QSet<QDate> habitDates;
    const QDate selectedDate = calendar_->selectedDate();

    for (const Event &event : controller_.eventManager().events()) {
        eventDates.insert(event.date);
        if (event.date != selectedDate) continue;
        auto *item = new QTreeWidgetItem(eventTree_);
        item->setText(0, QStringLiteral("Событие"));
        item->setText(1, event.title);
        item->setText(2, event.time.toString(QStringLiteral("HH:mm")));
        item->setText(3, event.description);
        item->setData(0, Qt::UserRole, event.id);
        item->setData(0, Qt::UserRole + 1, EventItem);
        item->setForeground(0, QColor("#9b6cff"));
        if (event.id == previousId && previousKind == EventItem) eventTree_->setCurrentItem(item);
    }

    for (const Task &task : controller_.taskManager().tasks()) {
        if (task.deadline.isValid()) taskDates.insert(task.deadline);
        if (task.deadline != selectedDate) continue;
        auto *item = new QTreeWidgetItem(eventTree_);
        const bool completed = task.status == TaskStatus::Completed;
        item->setText(0, QStringLiteral("Задача"));
        item->setText(1, task.title);
        item->setText(2, completed ? QStringLiteral("Выполнена") : QStringLiteral("Активна"));
        item->setText(3, priorityText(task.priority));
        item->setData(0, Qt::UserRole, task.id);
        item->setData(0, Qt::UserRole + 1, TaskItem);
        item->setForeground(0, QColor("#38a6ff"));
        if (task.id == previousId && previousKind == TaskItem) eventTree_->setCurrentItem(item);
    }

    for (const Habit &habit : controller_.habitManager().habits()) {
        for (const QDate &date : habit.completedDates) habitDates.insert(date);
        if (habit.createdAt.isValid() && habit.createdAt > selectedDate) continue;
        const bool completed = std::find(habit.completedDates.begin(), habit.completedDates.end(),
                                         selectedDate) != habit.completedDates.end();
        auto *item = new QTreeWidgetItem(eventTree_);
        item->setText(0, QStringLiteral("Привычка"));
        item->setText(1, habit.title);
        item->setText(2, selectedDate > QDate::currentDate()
                             ? QStringLiteral("Запланирована")
                             : completed ? QStringLiteral("Выполнена") : QStringLiteral("Не выполнена"));
        item->setText(3, habit.description);
        item->setData(0, Qt::UserRole, habit.id);
        item->setData(0, Qt::UserRole + 1, HabitItem);
        item->setForeground(0, QColor("#38d98a"));
        if (habit.id == previousId && previousKind == HabitItem) eventTree_->setCurrentItem(item);
    }

    calendar_->setMarkedDates(eventDates, taskDates, habitDates);
    const bool hasPlans = eventTree_->topLevelItemCount() > 0;
    eventTree_->setVisible(hasPlans);
    emptyLabel_->setVisible(!hasPlans);
    updateButtons();
}

void CalendarPage::addEvent()
{
    Event event;
    event.date = calendar_->selectedDate();
    addSuggestedEvent(event);
}

void CalendarPage::addSuggestedEvent(const Event &suggested)
{
    Event event = suggested;
    while (showEventDialog(event, QStringLiteral("Новое событие"), this)) {
        bool conflict = false;
        for (const auto &other : controller_.eventManager().events()) {
            if (other.date == event.date && other.time.toString("HH:mm") == event.time.toString("HH:mm")) {
                conflict = true;
                break;
            }
        }
        if (conflict && QMessageBox::question(this, QStringLiteral("Совпадение времени"),
                QStringLiteral("На это время уже есть событие. Сохранить ещё одно?"),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
            continue;
        controller_.eventManager().addEvent(event);
        calendar_->setSelectedDate(event.date);
        return;
    }
}

void CalendarPage::editSelectedEvent()
{
    const int id = selectedEventId();
    for (const Event &current : controller_.eventManager().events()) {
        if (current.id != id) continue;
        Event event = current;
        if (showEventDialog(event, QStringLiteral("Изменение события"), this)) {
            controller_.eventManager().updateEvent(event);
            calendar_->setSelectedDate(event.date);
        }
        return;
    }
}

void CalendarPage::removeSelectedEvent()
{
    const int id = selectedEventId();
    if (id >= 0 && QMessageBox::question(this, QStringLiteral("Удаление события"),
                                         QStringLiteral("Удалить выбранное событие?"))
                       == QMessageBox::Yes) {
        controller_.eventManager().removeEvent(id);
    }
}

void CalendarPage::updateButtons()
{
    const QTreeWidgetItem *item = eventTree_->currentItem();
    const int kind = item == nullptr ? 0 : item->data(0, Qt::UserRole + 1).toInt();
    editButton_->setEnabled(kind == EventItem);
    deleteButton_->setEnabled(kind == EventItem);
    actionButton_->setVisible(kind == TaskItem || kind == HabitItem);
    if (kind == TaskItem) {
        actionButton_->setText(item->text(2) == QStringLiteral("Выполнена")
                                   ? QStringLiteral("Вернуть в работу")
                                   : QStringLiteral("Выполнить задачу"));
        actionButton_->setEnabled(true);
    } else if (kind == HabitItem) {
        actionButton_->setText(item->text(2) == QStringLiteral("Выполнена")
                                   ? QStringLiteral("Снять отметку")
                                   : QStringLiteral("Отметить привычку"));
        actionButton_->setEnabled(calendar_->selectedDate() <= QDate::currentDate());
    }
}

void CalendarPage::performSelectedAction()
{
    const QTreeWidgetItem *item = eventTree_->currentItem();
    if (item == nullptr) return;
    const int id = item->data(0, Qt::UserRole).toInt();
    const int kind = item->data(0, Qt::UserRole + 1).toInt();
    if (kind == TaskItem) {
        controller_.taskManager().setTaskCompleted(
            id, item->text(2) != QStringLiteral("Выполнена"));
    } else if (kind == HabitItem && calendar_->selectedDate() <= QDate::currentDate()) {
        controller_.habitManager().setCompleted(
            id, calendar_->selectedDate(), item->text(2) != QStringLiteral("Выполнена"));
    }
}

int CalendarPage::selectedEventId() const
{
    const QTreeWidgetItem *item = eventTree_->currentItem();
    if (item == nullptr || item->data(0, Qt::UserRole + 1).toInt() != EventItem) return -1;
    return item->data(0, Qt::UserRole).toInt();
}
