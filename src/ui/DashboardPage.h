#pragma once

#include <QWidget>

class ApplicationController;
class QLabel;
class QTreeWidget;
class ProductivityChartWidget;

// Показывает краткую сводку данных из всех разделов OneSpace.
class DashboardPage : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardPage(ApplicationController &controller, QWidget *parent = nullptr);

public slots:
    void refresh();

private:
    ApplicationController &controller_;
    QLabel *taskValueLabel_ = nullptr;
    QLabel *eventValueLabel_ = nullptr;
    QLabel *habitValueLabel_ = nullptr;
    QLabel *balanceValueLabel_ = nullptr;
    QTreeWidget *todayTree_ = nullptr;
    QTreeWidget *upcomingTree_ = nullptr;
    ProductivityChartWidget *productivityChart_ = nullptr;
};
