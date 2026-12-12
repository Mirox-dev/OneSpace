#include "MainWindow.h"

#include "ApplicationController.h"
#include "CalendarPage.h"
#include "DashboardPage.h"
#include "FinancePage.h"
#include "HabitsPage.h"
#include "TasksPage.h"

#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QJsonArray>
#include <QJsonObject>
#include "services/AssistantService.h"
#include <QDialog>
#include <QListWidget>
#include <QDialogButtonBox>
#include <QPlainTextEdit>

MainWindow::MainWindow(ApplicationController &controller, QWidget *parent)
    : QMainWindow(parent), controller_(controller),
      commandParser_(controller.taskManager(), controller.financeManager())
{
    pageTitles_ << QStringLiteral("Обзор")
                << QStringLiteral("Календарь")
                << QStringLiteral("Задачи")
                << QStringLiteral("Привычки")
                << QStringLiteral("Финансы");

    setWindowTitle(QStringLiteral("OneSpace"));
    resize(1440, 900);
    setMinimumSize(1050, 680);

    createInterface();
    applyStyle();
    selectPage(0);

    connect(&controller_, &ApplicationController::storageError,
            this, [this](const QString &message) {
                QMessageBox::warning(this, QStringLiteral("Ошибка сохранения"), message);
            });

    if (!controller_.startupError().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Ошибка загрузки"),
                             controller_.startupError()
                                 + QStringLiteral("\nСуществующий файл не был перезаписан."));
    }
}

void MainWindow::createInterface()
{
    auto *centralWidget = new QWidget(this);
    centralWidget->setObjectName("appRoot");
    auto *rootLayout = new QHBoxLayout(centralWidget);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto *sidebar = new QFrame(centralWidget);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(224);
    auto *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(16, 28, 16, 22);
    sidebarLayout->setSpacing(7);

    auto *brand = new QLabel(QStringLiteral("OneSpace"), sidebar);
    brand->setObjectName("brandLabel");
    auto *tagline = new QLabel(QStringLiteral("ALL YOUR LIFE IN ONE SPACE"), sidebar);
    tagline->setObjectName("taglineLabel");

    sidebarLayout->addWidget(brand);
    sidebarLayout->addWidget(tagline);
    sidebarLayout->addSpacing(28);
    sidebarLayout->addWidget(createNavigationButton(QStringLiteral("Обзор"), 0));
    sidebarLayout->addWidget(createNavigationButton(QStringLiteral("Календарь"), 1));
    sidebarLayout->addWidget(createNavigationButton(QStringLiteral("Задачи"), 2));
    sidebarLayout->addWidget(createNavigationButton(QStringLiteral("Привычки"), 3));
    sidebarLayout->addWidget(createNavigationButton(QStringLiteral("Финансы"), 4));
    sidebarLayout->addStretch();

    auto *version = new QLabel(QStringLiteral("Учебный проект · Qt5"), sidebar);
    version->setObjectName("mutedText");
    sidebarLayout->addWidget(version);

    auto *content = new QWidget(centralWidget);
    content->setObjectName("contentArea");
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(30, 26, 30, 24);
    contentLayout->setSpacing(20);

    auto *headerLayout = new QHBoxLayout;
    headerLayout->setSpacing(12);

    sectionTitleLabel_ = new QLabel(content);
    sectionTitleLabel_->setObjectName("sectionTitle");

    QLocale russianLocale(QLocale::Russian, QLocale::Russia);
    auto *dateLabel = new QLabel(
        russianLocale.toString(QDate::currentDate(), QStringLiteral("dddd, d MMMM")), content);
    dateLabel->setObjectName("mutedText");

    auto *taskButton = new QPushButton(QStringLiteral("+ Задача"), content);
    auto *eventButton = new QPushButton(QStringLiteral("+ Событие"), content);
    auto *transactionButton = new QPushButton(QStringLiteral("+ Операция"), content);
    taskButton->setObjectName("quickButton");
    eventButton->setObjectName("quickButton");
    transactionButton->setObjectName("quickButton");

    headerLayout->addWidget(sectionTitleLabel_);
    headerLayout->addSpacing(8);
    headerLayout->addWidget(dateLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(taskButton);
    headerLayout->addWidget(eventButton);
    headerLayout->addWidget(transactionButton);

    pageStack_ = new QStackedWidget(content);
    auto *calendarPage = new CalendarPage(controller_, pageStack_);
    calendarPage_ = calendarPage;
    auto *tasksPage = new TasksPage(controller_, pageStack_);
    tasksPage_ = tasksPage;
    auto *financePage = new FinancePage(controller_, pageStack_);
    pageStack_->addWidget(new DashboardPage(controller_, pageStack_));
    pageStack_->addWidget(calendarPage);
    pageStack_->addWidget(tasksPage);
    pageStack_->addWidget(new HabitsPage(controller_, pageStack_));
    pageStack_->addWidget(financePage);

    connect(taskButton, &QPushButton::clicked, this, [this, tasksPage]() {
        selectPage(2);
        tasksPage->addTask();
    });
    connect(eventButton, &QPushButton::clicked, this, [this, calendarPage]() {
        selectPage(1);
        calendarPage->addEvent();
    });
    connect(transactionButton, &QPushButton::clicked, this, [this, financePage]() {
        selectPage(4);
        financePage->addTransaction();
    });
    connect(calendarPage, &CalendarPage::addTaskRequested,
            tasksPage, &TasksPage::addTaskForDate);

    commandInput_ = new QLineEdit(content);
    commandInput_->setPlaceholderText(
        QStringLiteral("Спросите о планах или напишите задачу, событие, доход, расход…"));
    commandResultLabel_ = new QLabel(content);
    commandResultLabel_->setObjectName("mutedText");
    commandResultLabel_->setTextFormat(Qt::PlainText);
    commandResultLabel_->hide();
    answer = new QPlainTextEdit(content);
    answer->setReadOnly(true);
    answer->setMaximumHeight(135);
    answer->hide();
    connect(commandInput_, &QLineEdit::textEdited, answer, &QWidget::hide);
    connect(commandInput_, &QLineEdit::returnPressed, this, &MainWindow::executeCommand);
    contentLayout->addLayout(headerLayout);
    contentLayout->addWidget(pageStack_, 1);
    contentLayout->addWidget(commandInput_);
    contentLayout->addWidget(commandResultLabel_);
    contentLayout->addWidget(answer);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(content, 1);
    setCentralWidget(centralWidget);
}

void MainWindow::startAssistant(const QString &text)
{
    auto *assistant = new AssistantService(this);
    commandInput_->setEnabled(false);
    commandResultLabel_->setText(QStringLiteral("Помощник обрабатывает запрос…"));
    commandResultLabel_->show();
    connect(assistant, &AssistantService::finished, this, [this, assistant, text](const QJsonObject &object) {
        assistant->deleteLater();
        commandInput_->setEnabled(true);
        if (object.contains("error")) {
            commandInput_->setText(text);
            commandResultLabel_->setText(object.value("error").toString());
        } else if (object.contains(QStringLiteral("reply"))) {
            commandResultLabel_->hide();
            answer->setPlainText(object.value("reply").toString());
            answer->show();
        } else if (object.value("kind").toString() == "habit") {
            Habit habit;
            habit.createdAt = QDate::fromString(object.value("date").toString(), Qt::ISODate);
            habit.title = object.value("title").toString();
            commandResultLabel_->hide();
            selectPage(3);
            qobject_cast<HabitsPage *>(pageStack_->widget(3))->suggest(habit);
        } else if (object.value("kind").toString() == "transaction") {
            Transaction item;
            item.amountMinor = object.value("amount").toVariant().toLongLong();
            item.category = object.value("category").toString();
            item.type = object.value("income").toBool() ? TransactionType::Income : TransactionType::Expense;
            item.date = QDate::fromString(object.value("date").toString(), Qt::ISODate);
            if (item.amountMinor <= 0 || item.amountMinor > 99999999999LL || !item.date.isValid()) {
                commandResultLabel_->setText(QStringLiteral("Проверьте сумму и дату."));
            } else {
                commandResultLabel_->hide();
                selectPage(4);
                qobject_cast<FinancePage *>(pageStack_->widget(4))->suggest(item);
            }
        } else if (object.contains("steps")) {
            commandResultLabel_->hide();
            selectPage(2);
            QDialog dialog(this);
            dialog.setWindowTitle(QStringLiteral("Выберите задачи"));
            auto *layout = new QVBoxLayout(&dialog);
            auto *list = new QListWidget(&dialog);
            list->setMinimumWidth(460);
            for (const auto &step : object.value("steps").toArray()) {
                auto *item = new QListWidgetItem(step.toString(), list);
                item->setCheckState(Qt::Checked);
                item->setFlags(item->flags() | Qt::ItemIsEditable);
            }
            layout->addWidget(list);
            auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
            layout->addWidget(buttons);
            connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
            connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
            if (dialog.exec() != QDialog::Accepted) return;
            for (int i = 0; i < list->count(); ++i) {
                Task task;
                task.title = list->item(i)->text().trimmed();
                if (list->item(i)->checkState() == Qt::Checked && !task.title.isEmpty())
                    controller_.taskManager().addTask(task);
            }
        } else if (object.value(QStringLiteral("kind")).toString() == QStringLiteral("event")) {
            const QString title = object.value(QStringLiteral("title")).toString().trimmed();
            const QString dateText = object.value(QStringLiteral("date")).toString();
            const QString timeText = object.value(QStringLiteral("time")).toString();
            const QDate date = QDate::fromString(dateText, Qt::ISODate);
            const QTime time = QTime::fromString(timeText, QStringLiteral("HH:mm"));
            if (title.isEmpty() || (!dateText.isEmpty() && !date.isValid())
                || (!timeText.isEmpty() && !time.isValid())) {
                commandResultLabel_->setText(QStringLiteral("Помощник вернул некорректное событие."));
            } else {
                Event event;
                event.title = title;
                event.description = object.value(QStringLiteral("description")).toString();
                event.date = date;
                event.time = time;
                commandResultLabel_->hide();
                selectPage(1);
                calendarPage_->addSuggestedEvent(event);
            }
        } else {
            const QString title = object.value(QStringLiteral("title")).toString().trimmed();
            const QString deadlineText = object.value(QStringLiteral("deadline")).toString();
            const QString priority = object.value(QStringLiteral("priority")).toString();
            const QDate deadline = QDate::fromString(deadlineText, Qt::ISODate);
            if (title.isEmpty() || (!deadlineText.isEmpty() && !deadline.isValid())
                || (priority != QStringLiteral("low") && priority != QStringLiteral("medium")
                    && priority != QStringLiteral("high"))) {
                commandResultLabel_->setText(QStringLiteral("Помощник вернул некорректные поля задачи."));
            } else {
                Task task;
                task.title = title;
                task.description = object.value(QStringLiteral("description")).toString();
                task.deadline = deadline;
                task.priority = priority == QStringLiteral("high") ? TaskPriority::High
                              : priority == QStringLiteral("low") ? TaskPriority::Low
                              : TaskPriority::Medium;
                commandResultLabel_->hide();
                selectPage(2);
                tasksPage_->addSuggestedTask(task);
            }
        }
    });
    assistant->run(controller_, text);
}

void MainWindow::executeCommand()
{
    const QString command = commandInput_->text().trimmed();
    if (command.isEmpty()) return;
    commandInput_->clear();
    if (command.startsWith(QStringLiteral("задача "), Qt::CaseInsensitive)
        || command.startsWith(QStringLiteral("доход "), Qt::CaseInsensitive)
        || command.startsWith(QStringLiteral("расход "), Qt::CaseInsensitive)) {
        commandResultLabel_->setText(commandParser_.execute(command));
        commandResultLabel_->show();
    } else {
        startAssistant(command);
    }
}

void MainWindow::applyStyle()
{
    setStyleSheet(QStringLiteral(R"(
        QMainWindow {
            background-color: #101012;
        }
        QWidget {
            background-color: transparent;
            color: #f5f5f7;
            font-family: "SF Pro Text", "Helvetica Neue", "Segoe UI", sans-serif;
            font-size: 14px;
        }
        QWidget#appRoot, QWidget#contentArea {
            background-color: #161618;
        }
        QDialog {
            background-color: #1c1c1e;
        }
        QFrame#sidebar {
            background-color: #101012;
            border-right: 1px solid #2a2a2d;
        }
        QLabel#brandLabel {
            font-size: 24px;
            font-weight: 700;
            color: #ffffff;
        }
        QLabel#taglineLabel, QLabel#cardCaption {
            color: #77777f;
            font-size: 9px;
            font-weight: 600;
        }
        QLabel#sectionTitle {
            font-size: 28px;
            font-weight: 700;
            color: #ffffff;
        }
        QLabel#cardValue {
            font-size: 29px;
            font-weight: 700;
        }
        QLabel#panelTitle {
            font-size: 16px;
            font-weight: 600;
            color: #ffffff;
        }
        QLabel#mutedText {
            color: #8e8e93;
        }
        QPushButton {
            min-height: 20px;
            border: 1px solid #3a3a3e;
            border-radius: 10px;
            background-color: #2a2a2d;
            color: #f5f5f7;
            padding: 9px 15px;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: #343438;
            border-color: #4a4a50;
        }
        QPushButton:pressed {
            background-color: #222225;
        }
        QPushButton:disabled {
            color: #606065;
            background-color: #202023;
            border-color: #2b2b2f;
        }
        QPushButton#navigationButton {
            border: none;
            border-radius: 10px;
            background-color: transparent;
            color: #a1a1a8;
            padding: 11px 14px;
            text-align: left;
            font-size: 14px;
            font-weight: 500;
        }
        QPushButton#navigationButton:hover {
            color: #ffffff;
            background-color: #1c1c1f;
        }
        QPushButton#navigationButton:checked {
            color: #ffffff;
            background-color: #2a2a2e;
            font-weight: 600;
        }
        QPushButton#quickButton {
            background-color: #242427;
            border-color: #35353a;
            border-radius: 10px;
            padding: 8px 14px;
        }
        QPushButton#primaryButton {
            border-color: #0a84ff;
            background-color: #0a84ff;
            color: #ffffff;
            font-weight: 600;
        }
        QPushButton#primaryButton:hover {
            background-color: #2793ff;
            border-color: #2793ff;
        }
        QFrame#summaryCard, QFrame#dashboardPanel, QFrame#contentPanel {
            background-color: #1d1d20;
            border: 1px solid #303034;
            border-radius: 16px;
        }
        QFrame#metricCard {
            background-color: #252528;
            border: 1px solid #343438;
            border-radius: 13px;
        }
        QLineEdit, QTextEdit, QComboBox, QDateEdit, QTimeEdit,
        QDoubleSpinBox, QTreeWidget, QListWidget {
            min-height: 24px;
            padding: 10px 13px;
            border: 1px solid #38383d;
            border-radius: 11px;
            background-color: #242427;
            color: #f5f5f7;
            selection-background-color: #0a84ff;
            outline: none;
        }
        QTextEdit {
            min-height: 76px;
            padding: 12px;
        }
        QComboBox, QDateEdit, QTimeEdit, QDoubleSpinBox {
            padding-right: 30px;
        }
        QComboBox::drop-down, QDateEdit::drop-down, QTimeEdit::drop-down {
            subcontrol-origin: padding;
            subcontrol-position: top right;
            width: 28px;
            border: none;
            border-left: 1px solid #38383d;
            border-top-right-radius: 10px;
            border-bottom-right-radius: 10px;
            background-color: #2d2d31;
        }
        QComboBox::down-arrow, QDateEdit::down-arrow, QTimeEdit::down-arrow {
            width: 8px;
            height: 8px;
        }
        QComboBox QAbstractItemView {
            background-color: #2a2a2e;
            color: #f5f5f7;
            border: 1px solid #48484e;
            border-radius: 11px;
            padding: 6px;
            outline: none;
            selection-background-color: #3a3a40;
            selection-color: #ffffff;
        }
        QMenu {
            background-color: #2a2a2e;
            color: #f5f5f7;
            border: 1px solid #48484e;
            border-radius: 12px;
            padding: 7px;
        }
        QMenu::item {
            border-radius: 8px;
            padding: 8px 24px 8px 12px;
        }
        QMenu::item:selected {
            background-color: #3a3a40;
        }
        QLineEdit:focus, QTextEdit:focus, QComboBox:focus, QDateEdit:focus,
        QTreeWidget:focus, QListWidget:focus {
            border-color: #55555c;
        }
        QLineEdit:disabled {
            color: #606065;
            background-color: #202023;
        }
        QTreeWidget {
            padding: 0px;
            alternate-background-color: #222225;
            background-color: #1d1d20;
        }
        QListWidget {
            padding: 6px;
            background-color: #1d1d20;
        }
        QListWidget::item {
            min-height: 36px;
            padding: 6px 10px;
            border-radius: 8px;
        }
        QListWidget::item:selected {
            background-color: #3a3a3f;
            color: #ffffff;
        }
        QTreeWidget::item {
            min-height: 36px;
            padding: 5px 9px;
            border-bottom: 1px solid #29292d;
        }
        QTreeWidget::item:selected {
            background-color: #2f2f34;
            color: #ffffff;
        }
        QTreeWidget#dashboardTree {
            font-size: 12px;
        }
        QTreeWidget#dashboardTree::item {
            min-height: 27px;
            padding: 3px 7px;
        }
        QTreeWidget#dashboardTree QHeaderView::section {
            padding: 7px;
            font-size: 11px;
        }
        QHeaderView::section {
            background-color: #252528;
            color: #a1a1a8;
            border: none;
            border-bottom: 1px solid #38383d;
            padding: 10px;
            font-weight: 600;
        }
        QScrollBar:vertical {
            width: 8px;
            background: transparent;
            margin: 4px 1px;
        }
        QScrollBar::handle:vertical {
            background: #48484e;
            border-radius: 4px;
            min-height: 28px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QProgressBar {
            min-height: 5px;
            max-height: 5px;
            border: none;
            border-radius: 2px;
            background-color: #292d32;
        }
        QProgressBar::chunk {
            border-radius: 2px;
            background-color: #38d98a;
        }
        QCalendarWidget QWidget {
            alternate-background-color: #1d1d20;
            background-color: #1d1d20;
        }
        QCalendarWidget QAbstractItemView {
            background-color: #1d1d20;
            color: #f5f5f7;
            selection-background-color: #0a84ff;
            selection-color: #ffffff;
            border: 1px solid #303034;
            border-radius: 16px;
            outline: none;
        }
        QCalendarWidget#plannerCalendar QAbstractItemView {
            selection-background-color: transparent;
        }
        QCalendarWidget QToolButton {
            border: none;
            border-radius: 8px;
            background-color: transparent;
            padding: 7px 10px;
            color: #f5f5f7;
        }
        QCalendarWidget QToolButton:hover {
            background-color: #2a2a2e;
        }
        QToolTip {
            color: #ffffff;
            background-color: #2c2c2e;
            border: 1px solid #48484e;
            border-radius: 7px;
            padding: 6px 8px;
        }
    )"));
}

QPushButton *MainWindow::createNavigationButton(const QString &text, int pageIndex)
{
    auto *button = new QPushButton(text);
    button->setObjectName("navigationButton");
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);
    connect(button, &QPushButton::clicked, this, [this, pageIndex]() {
        selectPage(pageIndex);
    });
    navigationButtons_.push_back(button);
    return button;
}

void MainWindow::selectPage(int pageIndex)
{
    if (pageIndex < 0 || pageIndex >= pageStack_->count()) {
        return;
    }

    pageStack_->setCurrentIndex(pageIndex);
    sectionTitleLabel_->setText(pageTitles_.at(pageIndex));

    for (int index = 0; index < static_cast<int>(navigationButtons_.size()); ++index) {
        navigationButtons_[index]->setChecked(index == pageIndex);
    }
}
