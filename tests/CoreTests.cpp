#include "models/AppData.h"
#include "services/CommandParser.h"
#include "services/DataStorage.h"
#include "services/EventManager.h"
#include "services/FinanceManager.h"
#include "services/HabitManager.h"
#include "services/TaskManager.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

class CoreTests : public QObject
{
    Q_OBJECT

private slots:
    void taskOperations();
    void eventAndHabitOperations();
    void financeBalance();
    void commands();
    void storageRoundTrip();
    void damagedFileIsRejected();
};

void CoreTests::taskOperations()
{
    AppData data;
    TaskManager manager(data);
    Task task;
    task.title = QStringLiteral("Учебная задача");
    const int id = manager.addTask(task);
    QCOMPARE(data.tasks.size(), std::size_t(1));
    QVERIFY(manager.setTaskCompleted(id, true));
    QCOMPARE(data.tasks.front().status, TaskStatus::Completed);
    QCOMPARE(data.tasks.front().completedAt, QDate::currentDate());
    QVERIFY(manager.removeTask(id));
    QVERIFY(data.tasks.empty());
}

void CoreTests::eventAndHabitOperations()
{
    AppData data;
    EventManager eventManager(data);
    HabitManager habitManager(data);
    Event event;
    event.title = QStringLiteral("Встреча");
    event.date = QDate::currentDate();
    const int eventId = eventManager.addEvent(event);
    QCOMPARE(data.events.front().id, eventId);
    Habit habit;
    habit.title = QStringLiteral("Чтение");
    const int habitId = habitManager.addHabit(habit);
    QVERIFY(habitManager.setCompleted(habitId, QDate::currentDate(), true));
    QCOMPARE(data.habits.front().completedDates.size(), std::size_t(1));
}

void CoreTests::financeBalance()
{
    AppData data;
    FinanceManager manager(data);
    Transaction income;
    income.type = TransactionType::Income;
    income.amountMinor = 1000000;
    manager.addTransaction(income);
    Transaction expense;
    expense.amountMinor = 125050;
    manager.addTransaction(expense);
    QCOMPARE(manager.balanceMinor(), qint64(874950));
}

void CoreTests::commands()
{
    AppData data;
    TaskManager taskManager(data);
    FinanceManager financeManager(data);
    CommandParser parser(taskManager, financeManager);
    QCOMPARE(parser.execute(QStringLiteral("задача Купить продукты")),
             QStringLiteral("Задача добавлена."));
    QCOMPARE(parser.execute(QStringLiteral("расход 500,50 Еда")),
             QStringLiteral("Финансовая операция добавлена."));
    QCOMPARE(data.tasks.size(), std::size_t(1));
    QCOMPARE(data.transactions.front().amountMinor, qint64(50050));
}

void CoreTests::storageRoundTrip()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("data.json"));
    AppData source;
    Task task;
    task.id = 1;
    task.title = QStringLiteral("Сохранённая задача");
    task.createdAt = QDateTime::currentDateTime();
    source.tasks.push_back(task);
    DataStorage storage;
    QString error;
    QVERIFY2(storage.save(path, source, error), qPrintable(error));
    AppData loaded;
    QVERIFY2(storage.load(path, loaded, error), qPrintable(error));
    QCOMPARE(loaded.tasks.size(), std::size_t(1));
    QCOMPARE(loaded.tasks.front().title, task.title);
}

void CoreTests::damagedFileIsRejected()
{
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("broken.json"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("not json");
    file.close();
    AppData data;
    QString error;
    QVERIFY(!DataStorage().load(path, data, error));
    QVERIFY(!error.isEmpty());
}

QTEST_MAIN(CoreTests)
#include "CoreTests.moc"
