#pragma once

#include <QDate>
#include <QWidget>
#include <vector>

// Рисует отметки привычки за последние 14 дней и сообщает о нажатии на день.
class HabitGridWidget : public QWidget
{
    Q_OBJECT
public:
    explicit HabitGridWidget(QWidget *parent = nullptr);
    void setCompletedDates(const std::vector<QDate> &dates);
    QSize sizeHint() const override;
signals:
    void dateClicked(const QDate &date);
protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
private:
    QRect cellRect(int index) const;
    std::vector<QDate> completedDates_;
};
