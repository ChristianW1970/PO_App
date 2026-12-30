#pragma once

#include <QDate>
#include <QList>
#include <QString>
#include <QWidget>

class QTableWidget;

// Editable table of date ranges (from/to) with an optional extra column.
class PeriodTable : public QWidget
{
    Q_OBJECT

public:
    enum class ExtraColumn { None, Percent, Text };

    struct Row {
        QDate from;
        QDate to;
        int percent = 100;
        QString text;
    };

    PeriodTable(ExtraColumn extra, const QString &extraHeader, bool allowOverlap,
                const QString &addButtonText, QWidget *parent = nullptr);

    void setRows(const QList<Row> &rows);
    // Returns all rows sorted by start date.
    QList<Row> rows() const;
    // Checks from <= to and, if required, that periods do not overlap.
    bool validate(QString *errorMessage) const;

private:
    void appendRow(const Row &row);
    void addNewRow();
    void removeRowOf(QWidget *button);
    void sortRows(int column, Qt::SortOrder order);
    int removeColumn() const;

    ExtraColumn m_extra;
    bool m_allowOverlap;
    QTableWidget *m_table;
};
