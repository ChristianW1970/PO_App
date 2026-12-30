#pragma once

#include <QString>
#include <QVariant>

class QDate;
class QTableWidget;
class QTableWidgetItem;

// Content of a table cell: what is shown and by what it is sorted.
// Empty cells are shown as "-" and sorted first.
struct TableCell {
    TableCell(const QString &text) : text(text), key(text) {}
    TableCell(const QString &text, const QVariant &key) : text(text), key(key) {}

    static TableCell number(double value);
    static TableCell date(const QDate &date);

    QString text;
    QVariant key;
};

QTableWidgetItem *createTableItem(const TableCell &cell);

// Common look of all read-only tables; a click on a header cell sorts the rows.
// Sorting has to be switched off while the table is being filled.
void setUpTable(QTableWidget *table, const QStringList &headers, int stretchColumn);
