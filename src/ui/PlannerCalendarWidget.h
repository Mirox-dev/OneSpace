#pragma once

#include <QCalendarWidget>
#include <QSet>

// Календарь с цветными отметками событий, сроков задач и выполненных привычек.
class PlannerCalendarWidget : public QCalendarWidget
{
    Q_OBJECT

public:
    explicit PlannerCalendarWidget(QWidget *parent = nullptr);
    void setMarkedDates(const QSet<QDate> &eventDates,
                        const QSet<QDate> &taskDates,
                        const QSet<QDate> &habitDates);

protected:
    void paintCell(QPainter *painter, const QRect &rect, const QDate &date) const override;

private:
    QSet<QDate> eventDates_;
    QSet<QDate> taskDates_;
    QSet<QDate> habitDates_;
};
