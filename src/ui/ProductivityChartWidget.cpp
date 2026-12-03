#include "ProductivityChartWidget.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

ProductivityChartWidget::ProductivityChartWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(145);
}

void ProductivityChartWidget::setData(const QVector<double> &points,
                                      const QStringList &labels)
{
    points_ = points;
    labels_ = labels;
    update();
}

QSize ProductivityChartWidget::sizeHint() const
{
    return QSize(900, 170);
}

void ProductivityChartWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (points_.isEmpty()) return;

    const QRectF plot = rect().adjusted(42, 10, -18, -30);
    double maximum = 1.0;
    for (double point : points_) maximum = std::max(maximum, point);
    maximum = std::ceil(maximum);

    painter.setPen(QPen(QColor("#333338"), 1));
    for (int line = 0; line <= 3; ++line) {
        const qreal y = plot.bottom() - plot.height() * line / 3.0;
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        painter.setPen(QColor("#77777f"));
        painter.drawText(QRectF(0, y - 9, 35, 18), Qt::AlignRight | Qt::AlignVCenter,
                         QString::number(maximum * line / 3.0, 'f', 1));
        painter.setPen(QPen(QColor("#333338"), 1));
    }

    QPainterPath linePath;
    for (int index = 0; index < points_.size(); ++index) {
        const qreal x = points_.size() == 1
                            ? plot.center().x()
                            : plot.left() + plot.width() * index / (points_.size() - 1.0);
        const qreal y = plot.bottom() - plot.height() * points_.at(index) / maximum;
        if (index == 0) linePath.moveTo(x, y);
        else linePath.lineTo(x, y);
    }

    QPainterPath fillPath = linePath;
    fillPath.lineTo(plot.right(), plot.bottom());
    fillPath.lineTo(plot.left(), plot.bottom());
    fillPath.closeSubpath();
    QLinearGradient gradient(0, plot.top(), 0, plot.bottom());
    gradient.setColorAt(0, QColor(10, 132, 255, 105));
    gradient.setColorAt(1, QColor(10, 132, 255, 5));
    painter.fillPath(fillPath, gradient);

    painter.setPen(QPen(QColor("#0a84ff"), 2.5));
    painter.drawPath(linePath);
    for (int index = 0; index < points_.size(); ++index) {
        const qreal x = points_.size() == 1
                            ? plot.center().x()
                            : plot.left() + plot.width() * index / (points_.size() - 1.0);
        const qreal y = plot.bottom() - plot.height() * points_.at(index) / maximum;
        painter.setPen(QPen(QColor("#1d1d20"), 2));
        painter.setBrush(QColor("#0a84ff"));
        painter.drawEllipse(QPointF(x, y), 4.5, 4.5);
        painter.setPen(QColor("#8e8e93"));
        if (index < labels_.size()) {
            painter.drawText(QRectF(x - 30, plot.bottom() + 7, 60, 18),
                             Qt::AlignCenter, labels_.at(index));
        }
    }
}
