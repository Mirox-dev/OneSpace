#pragma once

#include <QStringList>
#include <QVector>
#include <QWidget>

// Рисует недельный график взвешенных баллов продуктивности.
class ProductivityChartWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ProductivityChartWidget(QWidget *parent = nullptr);
    void setData(const QVector<double> &points, const QStringList &labels);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<double> points_;
    QStringList labels_;
};
