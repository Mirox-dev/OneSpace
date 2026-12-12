#include <QDateEdit>
#include "HabitsPage.h"

#include "ApplicationController.h"
#include "HabitGridWidget.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>
#include <algorithm>

namespace {
bool showHabitDialog(Habit &habit, const QString &title, QWidget *parent)
{
    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.setMinimumWidth(400);
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    auto *start = new QDateEdit(habit.createdAt.isValid() ? habit.createdAt : QDate::currentDate(), &dialog);
    start->setCalendarPopup(true);
    if (!habit.id) form->addRow(QStringLiteral("Начало:"), start);
    else start->hide();
    auto *titleInput = new QLineEdit(habit.title, &dialog);
    auto *descriptionInput = new QTextEdit(&dialog);
    descriptionInput->setPlainText(habit.description);
    descriptionInput->setMaximumHeight(90);
    form->addRow(QStringLiteral("Название:"), titleInput);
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
                                 QStringLiteral("Введите название привычки."));
            continue;
        }
        if (!habit.id) habit.createdAt = start->date();
        habit.title = titleInput->text().trimmed();
        habit.description = descriptionInput->toPlainText().trimmed();
        return true;
    }
    return false;
}
}

HabitsPage::HabitsPage(ApplicationController &controller, QWidget *parent)
    : QWidget(parent), controller_(controller)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    auto *panel = new QFrame(this);
    panel->setObjectName("contentPanel");
    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(24, 22, 24, 22);
    auto *title = new QLabel(QStringLiteral("Трекер привычек"), panel);
    title->setObjectName("panelTitle");
    auto *content = new QHBoxLayout;
    habitList_ = new QListWidget(panel);
    habitList_->setMinimumWidth(260);
    auto *details = new QVBoxLayout;
    descriptionLabel_ = new QLabel(QStringLiteral("Выберите привычку слева."), panel);
    descriptionLabel_->setObjectName("mutedText");
    descriptionLabel_->setWordWrap(true);
    grid_ = new HabitGridWidget(panel);
    auto *hint = new QLabel(QStringLiteral("Последние 30 дней · нажмите на день, чтобы поставить или убрать отметку."), panel);
    hint->setObjectName("mutedText");
    details->addWidget(descriptionLabel_);
    details->addWidget(grid_);
    details->addWidget(hint);
    details->addStretch();
    content->addWidget(habitList_, 1);
    content->addLayout(details, 3);

    auto *addButton = new QPushButton(QStringLiteral("+ Добавить привычку"), panel);
    addButton->setObjectName("primaryButton");
    editButton_ = new QPushButton(QStringLiteral("Изменить"), panel);
    deleteButton_ = new QPushButton(QStringLiteral("Удалить"), panel);
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(addButton);
    buttons->addStretch();
    buttons->addWidget(editButton_);
    buttons->addWidget(deleteButton_);
    panelLayout->addWidget(title);
    panelLayout->addLayout(content, 1);
    panelLayout->addLayout(buttons);

    layout->addWidget(panel);

    connect(addButton, &QPushButton::clicked, this, &HabitsPage::addHabit);
    connect(editButton_, &QPushButton::clicked, this, &HabitsPage::editSelectedHabit);
    connect(deleteButton_, &QPushButton::clicked, this, &HabitsPage::removeSelectedHabit);
    connect(habitList_, &QListWidget::itemSelectionChanged, this, &HabitsPage::updateSelection);
    connect(grid_, &HabitGridWidget::dateClicked, this, &HabitsPage::toggleDate);
    connect(&controller_.habitManager(), &HabitManager::habitsChanged, this, &HabitsPage::refresh);
    refresh();
}

void HabitsPage::refresh()
{
    const int previousId = selectedHabitId();
    habitList_->clear();
    for (const Habit &habit : controller_.habitManager().habits()) {
        auto *item = new QListWidgetItem(habit.title, habitList_);
        item->setData(Qt::UserRole, habit.id);
        if (habit.id == previousId) habitList_->setCurrentItem(item);
    }
    if (habitList_->currentItem() == nullptr && habitList_->count() > 0)
        habitList_->setCurrentRow(0);
    updateSelection();
}

void HabitsPage::addHabit()
{
    suggest(Habit{});
}

void HabitsPage::suggest(Habit habit)
{
    if (showHabitDialog(habit, QStringLiteral("Новая привычка"), this))
        controller_.habitManager().addHabit(habit);
}

void HabitsPage::editSelectedHabit()
{
    const int id = selectedHabitId();
    for (const Habit &current : controller_.habitManager().habits()) {
        if (current.id != id) continue;
        Habit habit = current;
        if (showHabitDialog(habit, QStringLiteral("Изменение привычки"), this))
            controller_.habitManager().updateHabit(habit);
        return;
    }
}

void HabitsPage::removeSelectedHabit()
{
    const int id = selectedHabitId();
    if (id >= 0 && QMessageBox::question(this, QStringLiteral("Удаление привычки"),
                                         QStringLiteral("Удалить привычку и все её отметки?"))
                       == QMessageBox::Yes)
        controller_.habitManager().removeHabit(id);
}

void HabitsPage::toggleDate(const QDate &date)
{
    const int id = selectedHabitId();
    for (const Habit &habit : controller_.habitManager().habits()) {
        if (habit.id != id) continue;
        const bool completed = std::find(habit.completedDates.begin(), habit.completedDates.end(), date)
                               != habit.completedDates.end();
        controller_.habitManager().setCompleted(id, date, !completed);
        return;
    }
}

void HabitsPage::updateSelection()
{
    const int id = selectedHabitId();
    editButton_->setEnabled(id >= 0);
    deleteButton_->setEnabled(id >= 0);
    for (const Habit &habit : controller_.habitManager().habits()) {
        if (habit.id == id) {
            descriptionLabel_->setText(habit.description.isEmpty()
                                           ? QStringLiteral("Описание не указано.")
                                           : habit.description);
            grid_->setCompletedDates(habit.completedDates);
            grid_->setEnabled(true);
            return;
        }
    }
    descriptionLabel_->setText(QStringLiteral("Добавьте или выберите привычку."));
    grid_->setCompletedDates({});
    grid_->setEnabled(false);
}

int HabitsPage::selectedHabitId() const
{
    const QListWidgetItem *item = habitList_->currentItem();
    return item == nullptr ? -1 : item->data(Qt::UserRole).toInt();
}
