#pragma once
#include <QObject>
#include <QJsonObject>

class ApplicationController;

class AssistantService : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
    void run(ApplicationController &controller, const QString &text);

signals:
    void finished(const QJsonObject &result);
};
