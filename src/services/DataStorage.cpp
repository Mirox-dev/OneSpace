#include "DataStorage.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace {
QString dateToText(const QDate &date)
{
    return date.isValid() ? date.toString(Qt::ISODate) : QString();
}

bool requireArray(const QJsonObject &root, const QString &name, QJsonArray &array,
                  QString &errorText)
{
    if (!root.value(name).isArray()) {
        errorText = QStringLiteral("В файле данных отсутствует массив «%1».").arg(name);
        return false;
    }
    array = root.value(name).toArray();
    return true;
}
}

bool DataStorage::load(const QString &filePath, AppData &data, QString &errorText) const
{
    QFile file(filePath);
    if (!file.exists()) {
        return true;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        errorText = QStringLiteral("Не удалось открыть файл данных: %1").arg(file.errorString());
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        errorText = QStringLiteral("Файл данных повреждён: %1").arg(parseError.errorString());
        return false;
    }

    const QJsonObject root = document.object();
    QJsonArray tasksArray;
    QJsonArray eventsArray;
    QJsonArray habitsArray;
    QJsonArray transactionsArray;
    if (!requireArray(root, QStringLiteral("tasks"), tasksArray, errorText)
        || !requireArray(root, QStringLiteral("events"), eventsArray, errorText)
        || !requireArray(root, QStringLiteral("habits"), habitsArray, errorText)
        || !requireArray(root, QStringLiteral("transactions"), transactionsArray, errorText)) {
        return false;
    }

    AppData loadedData;
    for (const QJsonValue &value : tasksArray) {
        if (!value.isObject()) {
            errorText = QStringLiteral("Некорректная запись задачи в файле данных.");
            return false;
        }
        const QJsonObject object = value.toObject();
        Task task;
        task.id = object.value(QStringLiteral("id")).toInt();
        task.title = object.value(QStringLiteral("title")).toString();
        task.description = object.value(QStringLiteral("description")).toString();
        task.createdAt = QDateTime::fromString(object.value(QStringLiteral("createdAt")).toString(),
                                               Qt::ISODate);
        task.completedAt = QDate::fromString(object.value(QStringLiteral("completedAt")).toString(),
                                             Qt::ISODate);
        task.deadline = QDate::fromString(object.value(QStringLiteral("deadline")).toString(),
                                          Qt::ISODate);
        task.priority = static_cast<TaskPriority>(object.value(QStringLiteral("priority")).toInt(1));
        task.status = static_cast<TaskStatus>(object.value(QStringLiteral("status")).toInt());
        if (task.id <= 0 || task.title.trimmed().isEmpty()) {
            errorText = QStringLiteral("В файле данных найдена задача без номера или названия.");
            return false;
        }
        loadedData.tasks.push_back(task);
    }

    for (const QJsonValue &value : eventsArray) {
        const QJsonObject object = value.toObject();
        Event event;
        event.id = object.value(QStringLiteral("id")).toInt();
        event.title = object.value(QStringLiteral("title")).toString();
        event.date = QDate::fromString(object.value(QStringLiteral("date")).toString(), Qt::ISODate);
        event.time = QTime::fromString(object.value(QStringLiteral("time")).toString(), Qt::ISODate);
        event.description = object.value(QStringLiteral("description")).toString();
        if (!value.isObject() || event.id <= 0 || event.title.trimmed().isEmpty()
            || !event.date.isValid()) {
            errorText = QStringLiteral("Некорректная запись события в файле данных.");
            return false;
        }
        loadedData.events.push_back(event);
    }

    for (const QJsonValue &value : habitsArray) {
        const QJsonObject object = value.toObject();
        Habit habit;
        habit.id = object.value(QStringLiteral("id")).toInt();
        habit.title = object.value(QStringLiteral("title")).toString();
        habit.description = object.value(QStringLiteral("description")).toString();
        habit.createdAt = QDate::fromString(object.value(QStringLiteral("createdAt")).toString(),
                                            Qt::ISODate);
        const QJsonArray dates = object.value(QStringLiteral("completedDates")).toArray();
        for (const QJsonValue &dateValue : dates) {
            const QDate date = QDate::fromString(dateValue.toString(), Qt::ISODate);
            if (date.isValid()) {
                habit.completedDates.push_back(date);
            }
        }
        if (!value.isObject() || habit.id <= 0 || habit.title.trimmed().isEmpty()) {
            errorText = QStringLiteral("Некорректная запись привычки в файле данных.");
            return false;
        }
        loadedData.habits.push_back(habit);
    }

    for (const QJsonValue &value : transactionsArray) {
        const QJsonObject object = value.toObject();
        Transaction transaction;
        transaction.id = object.value(QStringLiteral("id")).toInt();
        transaction.type = static_cast<TransactionType>(object.value(QStringLiteral("type")).toInt());
        transaction.amountMinor = static_cast<qint64>(object.value(QStringLiteral("amountMinor")).toDouble());
        transaction.category = object.value(QStringLiteral("category")).toString();
        transaction.date = QDate::fromString(object.value(QStringLiteral("date")).toString(), Qt::ISODate);
        transaction.comment = object.value(QStringLiteral("comment")).toString();
        if (!value.isObject() || transaction.id <= 0 || transaction.amountMinor <= 0
            || transaction.category.trimmed().isEmpty() || !transaction.date.isValid()) {
            errorText = QStringLiteral("Некорректная финансовая операция в файле данных.");
            return false;
        }
        loadedData.transactions.push_back(transaction);
    }

    data = std::move(loadedData);
    return true;
}

bool DataStorage::save(const QString &filePath, const AppData &data, QString &errorText) const
{
    QJsonArray tasksArray;
    for (const Task &task : data.tasks) {
        QJsonObject object;
        object.insert(QStringLiteral("id"), task.id);
        object.insert(QStringLiteral("title"), task.title);
        object.insert(QStringLiteral("description"), task.description);
        object.insert(QStringLiteral("createdAt"), task.createdAt.toString(Qt::ISODate));
        object.insert(QStringLiteral("completedAt"), dateToText(task.completedAt));
        object.insert(QStringLiteral("deadline"), dateToText(task.deadline));
        object.insert(QStringLiteral("priority"), static_cast<int>(task.priority));
        object.insert(QStringLiteral("status"), static_cast<int>(task.status));
        tasksArray.append(object);
    }

    QJsonArray eventsArray;
    for (const Event &event : data.events) {
        QJsonObject object;
        object.insert(QStringLiteral("id"), event.id);
        object.insert(QStringLiteral("title"), event.title);
        object.insert(QStringLiteral("date"), dateToText(event.date));
        object.insert(QStringLiteral("time"), event.time.toString(Qt::ISODate));
        object.insert(QStringLiteral("description"), event.description);
        eventsArray.append(object);
    }

    QJsonArray habitsArray;
    for (const Habit &habit : data.habits) {
        QJsonArray dates;
        for (const QDate &date : habit.completedDates) {
            dates.append(dateToText(date));
        }
        QJsonObject object;
        object.insert(QStringLiteral("id"), habit.id);
        object.insert(QStringLiteral("title"), habit.title);
        object.insert(QStringLiteral("description"), habit.description);
        object.insert(QStringLiteral("createdAt"), dateToText(habit.createdAt));
        object.insert(QStringLiteral("completedDates"), dates);
        habitsArray.append(object);
    }

    QJsonArray transactionsArray;
    for (const Transaction &transaction : data.transactions) {
        QJsonObject object;
        object.insert(QStringLiteral("id"), transaction.id);
        object.insert(QStringLiteral("type"), static_cast<int>(transaction.type));
        object.insert(QStringLiteral("amountMinor"), static_cast<double>(transaction.amountMinor));
        object.insert(QStringLiteral("category"), transaction.category);
        object.insert(QStringLiteral("date"), dateToText(transaction.date));
        object.insert(QStringLiteral("comment"), transaction.comment);
        transactionsArray.append(object);
    }

    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("tasks"), tasksArray);
    root.insert(QStringLiteral("events"), eventsArray);
    root.insert(QStringLiteral("habits"), habitsArray);
    root.insert(QStringLiteral("transactions"), transactionsArray);

    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        errorText = QStringLiteral("Не удалось открыть файл для сохранения: %1").arg(file.errorString());
        return false;
    }
    if (file.write(QJsonDocument(root).toJson(QJsonDocument::Indented)) < 0 || !file.commit()) {
        errorText = QStringLiteral("Не удалось сохранить данные: %1").arg(file.errorString());
        return false;
    }
    return true;
}
