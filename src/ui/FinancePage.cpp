#include "FinancePage.h"

#include "ApplicationController.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

namespace {
QString moneyText(qint64 amountMinor)
{
    return QStringLiteral("%1 ₽").arg(amountMinor / 100.0, 0, 'f', 2);
}

QFrame *createMetricCard(const QString &caption, QLabel *&valueLabel,
                         const QString &color, QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName("metricCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 13, 16, 13);
    layout->setSpacing(5);
    auto *captionLabel = new QLabel(caption, card);
    captionLabel->setObjectName("cardCaption");
    valueLabel = new QLabel(card);
    valueLabel->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 600; color: %1;")
                                 .arg(color));
    layout->addWidget(captionLabel);
    layout->addWidget(valueLabel);
    return card;
}

bool showTransactionDialog(Transaction &transaction, const QString &title, QWidget *parent)
{
    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.setMinimumWidth(400);
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    auto *typeInput = new QComboBox(&dialog);
    typeInput->addItem(QStringLiteral("Расход"), static_cast<int>(TransactionType::Expense));
    typeInput->addItem(QStringLiteral("Доход"), static_cast<int>(TransactionType::Income));
    typeInput->setCurrentIndex(typeInput->findData(static_cast<int>(transaction.type)));
    auto *amountInput = new QDoubleSpinBox(&dialog);
    amountInput->setRange(0.01, 999999999.99);
    amountInput->setDecimals(2);
    amountInput->setSuffix(QStringLiteral(" ₽"));
    amountInput->setValue(transaction.amountMinor > 0 ? transaction.amountMinor / 100.0 : 100.0);
    auto *categoryInput = new QLineEdit(transaction.category, &dialog);
    categoryInput->setPlaceholderText(QStringLiteral("Например, Еда"));
    auto *dateInput = new QDateEdit(transaction.date.isValid() ? transaction.date : QDate::currentDate(), &dialog);
    dateInput->setCalendarPopup(true);
    dateInput->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    auto *commentInput = new QLineEdit(transaction.comment, &dialog);
    form->addRow(QStringLiteral("Тип:"), typeInput);
    form->addRow(QStringLiteral("Сумма:"), amountInput);
    form->addRow(QStringLiteral("Категория:"), categoryInput);
    form->addRow(QStringLiteral("Дата:"), dateInput);
    form->addRow(QStringLiteral("Комментарий:"), commentInput);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Сохранить"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Отмена"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addLayout(form);
    layout->addWidget(buttons);
    while (dialog.exec() == QDialog::Accepted) {
        if (categoryInput->text().trimmed().isEmpty()) {
            QMessageBox::warning(&dialog, QStringLiteral("Проверьте данные"),
                                 QStringLiteral("Введите категорию операции."));
            continue;
        }
        transaction.type = static_cast<TransactionType>(typeInput->currentData().toInt());
        transaction.amountMinor = static_cast<qint64>(amountInput->value() * 100.0 + 0.5);
        transaction.category = categoryInput->text().trimmed();
        transaction.date = dateInput->date();
        transaction.comment = commentInput->text().trimmed();
        return true;
    }
    return false;
}
}

FinancePage::FinancePage(ApplicationController &controller, QWidget *parent)
    : QWidget(parent), controller_(controller)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    auto *panel = new QFrame(this);
    panel->setObjectName("contentPanel");
    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(24, 22, 24, 22);
    auto *title = new QLabel(QStringLiteral("Личные финансы"), panel);
    title->setObjectName("panelTitle");
    auto *summary = new QHBoxLayout;
    summary->setSpacing(12);
    summary->addWidget(createMetricCard(QStringLiteral("БАЛАНС"), balanceLabel_,
                                        QStringLiteral("#f5f5f7"), panel));
    summary->addWidget(createMetricCard(QStringLiteral("ДОХОДЫ"), incomeLabel_,
                                        QStringLiteral("#30d158"), panel));
    summary->addWidget(createMetricCard(QStringLiteral("РАСХОДЫ"), expenseLabel_,
                                        QStringLiteral("#ff6961"), panel));

    transactionTree_ = new QTreeWidget(panel);
    transactionTree_->setColumnCount(5);
    transactionTree_->setHeaderLabels({QStringLiteral("Дата"), QStringLiteral("Тип"),
                                       QStringLiteral("Категория"), QStringLiteral("Комментарий"),
                                       QStringLiteral("Сумма")});
    transactionTree_->setRootIsDecorated(false);
    transactionTree_->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    transactionTree_->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    transactionTree_->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    transactionTree_->header()->setSectionResizeMode(3, QHeaderView::Stretch);
    transactionTree_->header()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    emptyLabel_ = new QLabel(QStringLiteral("Операций пока нет\nДобавьте первый доход или расход"), panel);
    emptyLabel_->setObjectName("mutedText");
    emptyLabel_->setAlignment(Qt::AlignCenter);
    auto *addButton = new QPushButton(QStringLiteral("+ Добавить операцию"), panel);
    addButton->setObjectName("primaryButton");
    editButton_ = new QPushButton(QStringLiteral("Изменить"), panel);
    deleteButton_ = new QPushButton(QStringLiteral("Удалить"), panel);
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(addButton);
    buttons->addStretch();
    buttons->addWidget(editButton_);
    buttons->addWidget(deleteButton_);
    panelLayout->addWidget(title);
    panelLayout->addLayout(summary);
    panelLayout->addWidget(transactionTree_, 1);
    panelLayout->addWidget(emptyLabel_, 1);
    panelLayout->addLayout(buttons);

    layout->addWidget(panel);

    connect(addButton, &QPushButton::clicked, this, &FinancePage::addTransaction);
    connect(editButton_, &QPushButton::clicked, this, &FinancePage::editSelectedTransaction);
    connect(deleteButton_, &QPushButton::clicked, this, &FinancePage::removeSelectedTransaction);
    connect(transactionTree_, &QTreeWidget::itemSelectionChanged, this, &FinancePage::updateButtons);
    connect(transactionTree_, &QTreeWidget::itemDoubleClicked,
            this, [this](QTreeWidgetItem *, int) { editSelectedTransaction(); });
    connect(&controller_.financeManager(), &FinanceManager::transactionsChanged,
            this, &FinancePage::refresh);
    refresh();
}

void FinancePage::refresh()
{
    const int previousId = selectedTransactionId();
    transactionTree_->clear();
    qint64 income = 0;
    qint64 expense = 0;
    for (const Transaction &transaction : controller_.financeManager().transactions()) {
        if (transaction.type == TransactionType::Income) income += transaction.amountMinor;
        else expense += transaction.amountMinor;
        auto *item = new QTreeWidgetItem(transactionTree_);
        item->setText(0, transaction.date.toString(QStringLiteral("dd.MM.yyyy")));
        item->setText(1, transaction.type == TransactionType::Income
                             ? QStringLiteral("Доход") : QStringLiteral("Расход"));
        item->setText(2, transaction.category);
        item->setText(3, transaction.comment);
        item->setText(4, moneyText(transaction.amountMinor));
        item->setData(0, Qt::UserRole, transaction.id);
        if (transaction.id == previousId) transactionTree_->setCurrentItem(item);
    }
    balanceLabel_->setText(moneyText(income - expense));
    incomeLabel_->setText(moneyText(income));
    expenseLabel_->setText(moneyText(expense));
    const bool hasTransactions = transactionTree_->topLevelItemCount() > 0;
    transactionTree_->setVisible(hasTransactions);
    emptyLabel_->setVisible(!hasTransactions);
    updateButtons();
}

void FinancePage::addTransaction()
{
    suggest(Transaction{});
}

void FinancePage::suggest(Transaction transaction)
{
    if (showTransactionDialog(transaction, QStringLiteral("Новая операция"), this))
        controller_.financeManager().addTransaction(transaction);
}

void FinancePage::editSelectedTransaction()
{
    const int id = selectedTransactionId();
    for (const Transaction &current : controller_.financeManager().transactions()) {
        if (current.id != id) continue;
        Transaction transaction = current;
        if (showTransactionDialog(transaction, QStringLiteral("Изменение операции"), this))
            controller_.financeManager().updateTransaction(transaction);
        return;
    }
}

void FinancePage::removeSelectedTransaction()
{
    const int id = selectedTransactionId();
    if (id >= 0 && QMessageBox::question(this, QStringLiteral("Удаление операции"),
                                         QStringLiteral("Удалить выбранную операцию?"))
                       == QMessageBox::Yes)
        controller_.financeManager().removeTransaction(id);
}

void FinancePage::updateButtons()
{
    const bool enabled = selectedTransactionId() >= 0;
    editButton_->setEnabled(enabled);
    deleteButton_->setEnabled(enabled);
}

int FinancePage::selectedTransactionId() const
{
    const QTreeWidgetItem *item = transactionTree_->currentItem();
    return item == nullptr ? -1 : item->data(0, Qt::UserRole).toInt();
}
