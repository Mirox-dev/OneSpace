#include "HabitGridWidget.h"
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>

HabitGridWidget::HabitGridWidget(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(260);
    setCursor(Qt::PointingHandCursor);
}

void HabitGridWidget::setCompletedDates(const std::vector<QDate> &dates)
{
    completedDates_ = dates;
    update();
}

QSize HabitGridWidget::sizeHint() const { return QSize(600, 270); }

void HabitGridWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QDate today = QDate::currentDate();
    const QStringList weekDays = {QStringLiteral("пн"), QStringLiteral("вт"),
                                  QStringLiteral("ср"), QStringLiteral("чт"),
                                  QStringLiteral("пт"), QStringLiteral("сб"),
                                  QStringLiteral("вс")};
    painter.setPen(QColor("#77777f"));
    for (int column = 0; column < 7; ++column) {
        const QRect headerRect(column * width() / 7, 0, width() / 7, 24);
        painter.drawText(headerRect, Qt::AlignCenter, weekDays.at(column));
    }

    for (int index = 0; index < 30; ++index) {
        const QDate date = today.addDays(index - 29);
        const bool completed = std::find(completedDates_.begin(), completedDates_.end(), date)
                               != completedDates_.end();
        const QRect rect = cellRect(index);
        painter.setPen(Qt::NoPen);
        painter.setBrush(completed ? QColor("#38d98a") : QColor("#292d32"));
        painter.drawRoundedRect(rect, 8, 8);
        if (date == today) {
            painter.setPen(QPen(QColor("#0a84ff"), 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(rect.adjusted(1, 1, -1, -1), 8, 8);
        }
        painter.setPen(completed ? QColor("#07130d") : QColor("#aeb4bc"));
        painter.drawText(rect, Qt::AlignCenter, QString::number(date.day()));
    }
}

void HabitGridWidget::mousePressEvent(QMouseEvent *event)
{
    for (int index = 0; index < 30; ++index) {
        if (cellRect(index).contains(event->pos())) {
            emit dateClicked(QDate::currentDate().addDays(index - 29));
            return;
        }
    }
}

QRect HabitGridWidget::cellRect(int index) const
{
    const QDate startDate = QDate::currentDate().addDays(-29);
    const int position = startDate.dayOfWeek() - 1 + index;
    const int row = position / 7;
    const int column = position % 7;
    const int horizontalSpacing = 8;
    const int verticalSpacing = 7;
    const int cellWidth = (width() - horizontalSpacing * 6) / 7;
    const int cellHeight = 31;
    return QRect(column * (cellWidth + horizontalSpacing),
                 31 + row * (cellHeight + verticalSpacing), cellWidth, cellHeight);
}
