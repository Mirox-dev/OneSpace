#include "TasksPage.h"

#include "ApplicationController.h"
#include "models/Task.h"

#include <QCheckBox>
#include <QComboBox>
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
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

#include <algorithm>
#include <vector>

namespace {
QString priorityText(TaskPriority priority)
{
    switch (priority) {
    case TaskPriority::Low:
        return QStringLiteral("Низкий");
    case TaskPriority::High:
        return QStringLiteral("Высокий");
    case TaskPriority::Medium:
    default:
        return QStringLiteral("Средний");
    }
}

// Заполняет задачу данными из небольшого модального окна.
bool showTaskDialog(Task &task, const QString &windowTitle, QWidget *parent)
{
    QDialog dialog(parent);
    dialog.setWindowTitle(windowTitle);
    dialog.setMinimumWidth(430);

    auto *layout = new QVBoxLayout(&dialog);
    auto *formLayout = new QFormLayout;

    auto *titleInput = new QLineEdit(&dialog);
    titleInput->setText(task.title);
    titleInput->setPlaceholderText(QStringLiteral("Например, подготовить презентацию"));

    auto *descriptionInput = new QTextEdit(&dialog);
    descriptionInput->setPlainText(task.description);
    descriptionInput->setPlaceholderText(QStringLiteral("Необязательное описание"));
    descriptionInput->setMaximumHeight(100);

    auto *priorityInput = new QComboBox(&dialog);
    priorityInput->addItem(QStringLiteral("Низкий"), static_cast<int>(TaskPriority::Low));
    priorityInput->addItem(QStringLiteral("Средний"), static_cast<int>(TaskPriority::Medium));
    priorityInput->addItem(QStringLiteral("Высокий"), static_cast<int>(TaskPriority::High));
    priorityInput->setCurrentIndex(priorityInput->findData(static_cast<int>(task.priority)));

    auto *deadlineEnabled = new QCheckBox(QStringLiteral("Указать срок"), &dialog);
    deadlineEnabled->setChecked(task.deadline.isValid());

    auto *deadlineInput = new QDateEdit(&dialog);
    deadlineInput->setCalendarPopup(true);
    deadlineInput->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    deadlineInput->setDate(task.deadline.isValid() ? task.deadline : QDate::currentDate());
    deadlineInput->setEnabled(deadlineEnabled->isChecked());

    QObject::connect(deadlineEnabled, &QCheckBox::toggled,
                     deadlineInput, &QDateEdit::setEnabled);

    formLayout->addRow(QStringLiteral("Название:"), titleInput);
    formLayout->addRow(QStringLiteral("Описание:"), descriptionInput);
    formLayout->addRow(QStringLiteral("Приоритет:"), priorityInput);
    formLayout->addRow(deadlineEnabled, deadlineInput);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
                                         &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Сохранить"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Отмена"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    layout->addLayout(formLayout);
    layout->addWidget(buttons);

    while (dialog.exec() == QDialog::Accepted) {
        const QString title = titleInput->text().trimmed();
        if (title.isEmpty()) {
            QMessageBox::warning(&dialog, QStringLiteral("Проверьте данные"),
                                 QStringLiteral("Введите название задачи."));
            continue;
        }

        task.title = title;
        task.description = descriptionInput->toPlainText().trimmed();
        task.priority = static_cast<TaskPriority>(priorityInput->currentData().toInt());
        task.deadline = deadlineEnabled->isChecked() ? deadlineInput->date() : QDate();
        return true;
    }

    return false;
}
}

TasksPage::TasksPage(ApplicationController &controller, QWidget *parent)
    : QWidget(parent), controller_(controller)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(18);

    searchInput_ = new QLineEdit(this);
    searchInput_->setPlaceholderText(QStringLiteral("Поиск задач..."));

    auto *panel = new QFrame(this);
    panel->setObjectName("contentPanel");
    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(24, 22, 24, 22);
    panelLayout->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("Список задач"), panel);
    title->setObjectName("panelTitle");

    taskTree_ = new QTreeWidget(panel);
    taskTree_->setColumnCount(4);
    taskTree_->setHeaderLabels({QStringLiteral("Задача"), QStringLiteral("Срок"),
                                QStringLiteral("Приоритет"), QStringLiteral("Статус")});
    taskTree_->setRootIsDecorated(false);
    taskTree_->setAlternatingRowColors(true);
    taskTree_->setSelectionMode(QAbstractItemView::SingleSelection);
    taskTree_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    taskTree_->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    taskTree_->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    taskTree_->header()->setSectionResizeMode(3, QHeaderView::ResizeToContents);

    emptyLabel_ = new QLabel(QStringLiteral("Создайте первую задачу, чтобы она появилась здесь."),
                             panel);
    emptyLabel_->setObjectName("mutedText");
    emptyLabel_->setAlignment(Qt::AlignCenter);

    auto *addButton = new QPushButton(QStringLiteral("+ Добавить задачу"), panel);
    addButton->setObjectName("primaryButton");

    editButton_ = new QPushButton(QStringLiteral("Изменить"), panel);
    completeButton_ = new QPushButton(QStringLiteral("Выполнить"), panel);
    deleteButton_ = new QPushButton(QStringLiteral("Удалить"), panel);

    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->addWidget(addButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(editButton_);
    buttonLayout->addWidget(completeButton_);
    buttonLayout->addWidget(deleteButton_);

    panelLayout->addWidget(title);
    panelLayout->addWidget(taskTree_, 1);
    panelLayout->addWidget(emptyLabel_, 1);
    panelLayout->addLayout(buttonLayout);

    connect(searchInput_, &QLineEdit::textChanged, this, &TasksPage::refresh);
    connect(addButton, &QPushButton::clicked, this, &TasksPage::addTask);
    connect(editButton_, &QPushButton::clicked, this, &TasksPage::editSelectedTask);
    connect(completeButton_, &QPushButton::clicked, this, &TasksPage::toggleSelectedTask);
    connect(deleteButton_, &QPushButton::clicked, this, &TasksPage::removeSelectedTask);
    connect(taskTree_, &QTreeWidget::itemSelectionChanged, this, &TasksPage::updateButtons);
    connect(taskTree_, &QTreeWidget::itemDoubleClicked,
            this, [this](QTreeWidgetItem *, int) { editSelectedTask(); });
    connect(&controller_.taskManager(), &TaskManager::tasksChanged,
            this, &TasksPage::refresh);

    layout->addWidget(searchInput_);
    layout->addWidget(panel, 1);

    refresh();
}

void TasksPage::refresh()
{
    const int previousId = selectedTaskId();
    const QString searchText = searchInput_->text().trimmed();
    taskTree_->clear();

    std::vector<const Task *> visibleTasks;
    for (const Task &task : controller_.taskManager().tasks()) {
        const bool matchesTitle = task.title.contains(searchText, Qt::CaseInsensitive);
        const bool matchesDescription = task.description.contains(searchText, Qt::CaseInsensitive);
        if (matchesTitle || matchesDescription) visibleTasks.push_back(&task);
    }
    std::stable_sort(visibleTasks.begin(), visibleTasks.end(), [](const Task *left, const Task *right) {
        if (left->status != right->status) return left->status == TaskStatus::Active;
        if (left->deadline.isValid() != right->deadline.isValid()) return left->deadline.isValid();
        if (left->deadline != right->deadline) return left->deadline < right->deadline;
        return left->priority > right->priority;
    });

    for (const Task *visibleTask : visibleTasks) {
        const Task &task = *visibleTask;
        const QString deadlineText = task.deadline.isValid()
                                         ? task.deadline.toString(QStringLiteral("dd.MM.yyyy"))
                                         : QStringLiteral("Без срока");
        const QString statusText = task.status == TaskStatus::Completed
                                       ? QStringLiteral("Выполнена")
                                       : QStringLiteral("Активна");

        auto *item = new QTreeWidgetItem(taskTree_);
        item->setText(0, task.title);
        item->setText(1, deadlineText);
        item->setText(2, priorityText(task.priority));
        item->setText(3, statusText);
        item->setData(0, Qt::UserRole, task.id);

        if (task.id == previousId) {
            taskTree_->setCurrentItem(item);
        }
    }

    const bool hasVisibleTasks = taskTree_->topLevelItemCount() > 0;
    taskTree_->setVisible(hasVisibleTasks);
    emptyLabel_->setVisible(!hasVisibleTasks);
    emptyLabel_->setText(searchText.isEmpty()
                             ? QStringLiteral("Создайте первую задачу, чтобы она появилась здесь.")
                             : QStringLiteral("По вашему запросу задачи не найдены."));
    updateButtons();
}

void TasksPage::addTask()
{
    Task task;
    if (showTaskDialog(task, QStringLiteral("Новая задача"), this)) {
        controller_.taskManager().addTask(task);
    }
}

void TasksPage::addTaskForDate(const QDate &date)
{
    Task task;
    task.deadline = date;
    if (showTaskDialog(task, QStringLiteral("Новая задача на выбранный день"), this)) {
        controller_.taskManager().addTask(task);
    }
}

void TasksPage::addSuggestedTask(const Task &suggestion)
{
    Task task = suggestion;
    if (showTaskDialog(task, QStringLiteral("Проверьте задачу от помощника"), this)) {
        controller_.taskManager().addTask(task);
    }
}

void TasksPage::editSelectedTask()
{
    const int taskId = selectedTaskId();
    for (const Task &currentTask : controller_.taskManager().tasks()) {
        if (currentTask.id != taskId) {
            continue;
        }

        Task editedTask = currentTask;
        if (showTaskDialog(editedTask, QStringLiteral("Изменение задачи"), this)) {
            controller_.taskManager().updateTask(editedTask);
        }
        return;
    }
}

void TasksPage::toggleSelectedTask()
{
    const int taskId = selectedTaskId();
    for (const Task &task : controller_.taskManager().tasks()) {
        if (task.id == taskId) {
            const bool shouldComplete = task.status != TaskStatus::Completed;
            controller_.taskManager().setTaskCompleted(taskId, shouldComplete);
            return;
        }
    }
}

void TasksPage::removeSelectedTask()
{
    const int taskId = selectedTaskId();
    if (taskId < 0) {
        return;
    }

    const auto answer = QMessageBox::question(
        this, QStringLiteral("Удаление задачи"),
        QStringLiteral("Удалить выбранную задачу? Это действие нельзя отменить."));
    if (answer == QMessageBox::Yes) {
        controller_.taskManager().removeTask(taskId);
    }
}

void TasksPage::updateButtons()
{
    const int taskId = selectedTaskId();
    const bool hasSelection = taskId >= 0;
    editButton_->setEnabled(hasSelection);
    completeButton_->setEnabled(hasSelection);
    deleteButton_->setEnabled(hasSelection);

    if (!hasSelection) {
        completeButton_->setText(QStringLiteral("Выполнить"));
        return;
    }

    for (const Task &task : controller_.taskManager().tasks()) {
        if (task.id == taskId) {
            completeButton_->setText(task.status == TaskStatus::Completed
                                         ? QStringLiteral("Вернуть в работу")
                                         : QStringLiteral("Выполнить"));
            return;
        }
    }
}

int TasksPage::selectedTaskId() const
{
    const QTreeWidgetItem *item = taskTree_->currentItem();
    return item == nullptr ? -1 : item->data(0, Qt::UserRole).toInt();
}
