#include "models/AppData.h"
#include "services/CommandParser.h"
#include "services/DataStorage.h"
#include "services/EventManager.h"
#include "services/FinanceManager.h"
#include "services/HabitManager.h"
#include "services/TaskManager.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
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
    void invalidRecordsAreRejected();
    void missingFileIsAllowed();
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
    const auto count = data.transactions.size();
    parser.execute(QStringLiteral("расход 999999999999999999999 Еда"));
    parser.execute(QStringLiteral("расход 90071992547409,92 Еда"));
    QCOMPARE(data.transactions.size(), count);
    parser.execute(QStringLiteral("расход 90071992547409,91 Еда"));
    QCOMPARE(data.transactions.size(), count + 1);
    QCOMPARE(data.transactions.back().amountMinor, qint64(9007199254740991LL));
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

void CoreTests::invalidRecordsAreRejected()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("data.json"));
    DataStorage storage;
    AppData source;
    Task task;
    task.id = 1;
    task.title = QStringLiteral("Задача");
    source.tasks.push_back(task);
    QString error;
    QVERIFY(storage.save(path, source, error));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    file.close();

    root.insert(QStringLiteral("version"), 99);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write(QJsonDocument(root).toJson());
    file.close();
    AppData loaded;
    QVERIFY(!storage.load(path, loaded, error));
    QVERIFY(loaded.tasks.empty());

    root.insert(QStringLiteral("version"), 1);
    QJsonArray tasks = root.value(QStringLiteral("tasks")).toArray();
    tasks.append(tasks.first());
    root.insert(QStringLiteral("tasks"), tasks);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write(QJsonDocument(root).toJson());
    file.close();
    QVERIFY(!storage.load(path, loaded, error));
    QVERIFY(loaded.tasks.empty());
}

void CoreTests::missingFileIsAllowed()
{
    QTemporaryDir directory;
    AppData data;
    QString error;
    QVERIFY(DataStorage().load(directory.filePath(QStringLiteral("missing.json")), data, error));
    QVERIFY(error.isEmpty());
}

QTEST_MAIN(CoreTests)
#include "CoreTests.moc"
