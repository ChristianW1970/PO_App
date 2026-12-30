#include "TableCell.h"

#include <QDate>
#include <QHeaderView>
#include <QTableWidget>

namespace {

constexpr int kSortKeyRole = Qt::UserRole + 1;

// Sorts by the key, so that numbers and dates are not compared as text.
class SortableItem : public QTableWidgetItem
{
public:
    using QTableWidgetItem::QTableWidgetItem;

    bool operator<(const QTableWidgetItem &other) const override
    {
        const QVariant a = data(kSortKeyRole);
        const QVariant b = other.data(kSortKeyRole);
        if (!a.isValid() || !b.isValid())
            return !a.isValid() && b.isValid();
        if (a.typeId() == QMetaType::QString && b.typeId() == QMetaType::QString)
            return a.toString().localeAwareCompare(b.toString()) < 0;
        return QVariant::compare(a, b) == QPartialOrdering::Less;
    }
};

} // namespace

TableCell TableCell::number(double value)
{
    return {QString::number(value), value};
}

TableCell TableCell::date(const QDate &date)
{
    return {date.toString("dd.MM.yyyy"), date.isValid() ? QVariant(date) : QVariant()};
}

QTableWidgetItem *createTableItem(const TableCell &cell)
{
    const bool empty = cell.text.isEmpty();
    auto *item = new SortableItem(empty ? QStringLiteral("-") : cell.text);
    item->setData(kSortKeyRole, empty ? QVariant() : cell.key);
    return item;
}

void setUpTable(QTableWidget *table, const QStringList &headers, int stretchColumn)
{
    table->setColumnCount(int(headers.size()));
    table->setHorizontalHeaderLabels(headers);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setWordWrap(false);

    QHeaderView *rows = table->verticalHeader();
    rows->setVisible(false);
    // Cells can have several lines.
    rows->setMinimumSectionSize(rows->defaultSectionSize());
    rows->setSectionResizeMode(QHeaderView::ResizeToContents);

    QHeaderView *columns = table->horizontalHeader();
    columns->setSectionResizeMode(QHeaderView::ResizeToContents);
    columns->setSectionResizeMode(stretchColumn, QHeaderView::Stretch);
    columns->setSortIndicator(0, Qt::AscendingOrder);
    table->setSortingEnabled(true);
}
