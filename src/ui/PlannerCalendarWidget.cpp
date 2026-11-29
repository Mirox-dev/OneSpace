#include "PlannerCalendarWidget.h"

#include <QIcon>
#include <QLocale>
#include <QPainter>
#include <QToolButton>

PlannerCalendarWidget::PlannerCalendarWidget(QWidget *parent)
    : QCalendarWidget(parent)
{
    setObjectName("plannerCalendar");
    setGridVisible(false);
    setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    setLocale(QLocale(QLocale::Russian, QLocale::Russia));

    if (auto *previousButton = findChild<QToolButton *>(QStringLiteral("qt_calendar_prevmonth"))) {
        previousButton->setIcon(QIcon());
        previousButton->setText(QStringLiteral("‹"));
    }
    if (auto *nextButton = findChild<QToolButton *>(QStringLiteral("qt_calendar_nextmonth"))) {
        nextButton->setIcon(QIcon());
        nextButton->setText(QStringLiteral("›"));
    }
}

void PlannerCalendarWidget::setMarkedDates(const QSet<QDate> &eventDates,
                                           const QSet<QDate> &taskDates,
                                           const QSet<QDate> &habitDates)
{
    eventDates_ = eventDates;
    taskDates_ = taskDates;
    habitDates_ = habitDates;
    updateCells();
}

void PlannerCalendarWidget::paintCell(QPainter *painter, const QRect &rect,
                                      const QDate &date) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    const bool selected = date == selectedDate();
    const bool today = date == QDate::currentDate();
    const bool currentMonth = date.month() == monthShown() && date.year() == yearShown();
    const int circleSize = qMin(34, qMin(rect.width() - 8, rect.height() - 10));
    const QRect circle(rect.center().x() - circleSize / 2,
                       rect.center().y() - circleSize / 2 - 3,
                       circleSize, circleSize);

    if (selected) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor("#0a84ff"));
        painter->drawEllipse(circle);
    } else if (today) {
        painter->setPen(QPen(QColor("#0a84ff"), 1.5));
        painter->setBrush(Qt::NoBrush);
        painter->drawEllipse(circle);
    }

    QColor textColor = currentMonth ? QColor("#f5f5f7") : QColor("#5e5e64");
    if (selected) textColor = QColor("#ffffff");
    painter->setPen(textColor);
    painter->drawText(circle, Qt::AlignCenter, QString::number(date.day()));

    QList<QColor> colors;
    if (eventDates_.contains(date)) colors.append(QColor("#9b6cff"));
    if (taskDates_.contains(date)) colors.append(QColor("#38a6ff"));
    if (habitDates_.contains(date)) colors.append(QColor("#38d98a"));
    if (colors.isEmpty()) {
        painter->restore();
        return;
    }

    painter->setPen(Qt::NoPen);
    const int dotSize = 5;
    const int gap = 3;
    const int totalWidth = colors.size() * dotSize + (colors.size() - 1) * gap;
    int x = rect.center().x() - totalWidth / 2;
    const int y = rect.bottom() - 8;
    for (const QColor &color : colors) {
        painter->setBrush(color);
        painter->drawEllipse(QRect(x, y, dotSize, dotSize));
        x += dotSize + gap;
    }
    painter->restore();
}
