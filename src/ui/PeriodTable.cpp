#include "PeriodTable.h"

#include "Widgets.h"

#include <QDateEdit>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

PeriodTable::PeriodTable(ExtraColumn extra, const QString &extraHeader, bool allowOverlap,
                         const QString &addButtonText, QWidget *parent)
    : QWidget(parent), m_extra(extra), m_allowOverlap(allowOverlap), m_table(new QTableWidget(this))
{
    QStringList headers{tr("Von"), tr("Bis")};
    if (m_extra != ExtraColumn::None)
        headers << extraHeader;
    headers << QString();

    m_table->setColumnCount(headers.size());
    m_table->setHorizontalHeaderLabels(headers);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionMode(QAbstractItemView::NoSelection);

    // Size the columns from the editor widgets themselves. ResizeToContents only
    // looks at items, not at cell widgets added later, which left newly added rows
    // squeezed into columns too narrow to show their values.
    const int margin = 12;
    QDateEdit dateProbe(QDate(2000, 12, 28));
    dateProbe.setDisplayFormat("dd.MM.yyyy");
    dateProbe.setCalendarPopup(true);
    QSpinBox spinProbe;
    spinProbe.setRange(0, 100);
    spinProbe.setSuffix(" %");
    QToolButton removeProbe;
    removeProbe.setText(tr("Entfernen"));

    QHeaderView *header = m_table->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Fixed);
    header->resizeSection(0, dateProbe.sizeHint().width() + margin);
    header->resizeSection(1, dateProbe.sizeHint().width() + margin);
    if (m_extra == ExtraColumn::Percent)
        header->resizeSection(2, spinProbe.sizeHint().width() + margin);
    else if (m_extra == ExtraColumn::Text)
        header->setSectionResizeMode(2, QHeaderView::Stretch);
    header->resizeSection(removeColumn(), removeProbe.sizeHint().width() + margin);
    if (m_extra != ExtraColumn::Text)
        header->setStretchLastSection(true);

    const int rowHeight = std::max(dateProbe.sizeHint().height(), spinProbe.sizeHint().height());
    m_table->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    m_table->verticalHeader()->setDefaultSectionSize(rowHeight + 4);

    // The built-in sorting does not move cell widgets. Rows start sorted by date.
    header->setSortIndicatorShown(true);
    header->setSortIndicator(0, Qt::AscendingOrder);
    connect(header, &QHeaderView::sortIndicatorChanged, this, &PeriodTable::sortRows);

    auto *addButton = new QPushButton(addButtonText, this);
    connect(addButton, &QPushButton::clicked, this, &PeriodTable::addNewRow);

    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->addWidget(addButton);
    buttonLayout->addStretch();

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_table);
    layout->addLayout(buttonLayout);
}

int PeriodTable::removeColumn() const
{
    return m_table->columnCount() - 1;
}

void PeriodTable::setRows(const QList<Row> &rows)
{
    m_table->setRowCount(0);
    for (const Row &row : rows)
        appendRow(row);
}

void PeriodTable::appendRow(const Row &row)
{
    const int r = m_table->rowCount();
    m_table->insertRow(r);

    QDateEdit *fromEdit = createDateEdit(row.from);
    QDateEdit *toEdit = createDateEdit(row.to);
    // Keep the end date consistent when the start date moves past it.
    connect(fromEdit, &QDateEdit::dateChanged, toEdit, [toEdit](const QDate &from) {
        if (toEdit->date() < from)
            toEdit->setDate(from);
    });
    m_table->setCellWidget(r, 0, fromEdit);
    m_table->setCellWidget(r, 1, toEdit);

    if (m_extra == ExtraColumn::Percent) {
        auto *spin = new QSpinBox;
        spin->setRange(0, 100);
        spin->setSingleStep(10);
        spin->setSuffix(" %");
        spin->setValue(row.percent);
        m_table->setCellWidget(r, 2, spin);
    } else if (m_extra == ExtraColumn::Text) {
        auto *edit = new QLineEdit(row.text);
        edit->setPlaceholderText(tr("Projektname"));
        m_table->setCellWidget(r, 2, edit);
    }

    auto *removeButton = new QToolButton;
    removeButton->setText(tr("Entfernen"));
    removeButton->setToolTip(tr("Diese Zeile entfernen"));
    connect(removeButton, &QToolButton::clicked, this,
            [this, removeButton] { removeRowOf(removeButton); });
    m_table->setCellWidget(r, removeColumn(), removeButton);
}

void PeriodTable::sortRows(int column, Qt::SortOrder order)
{
    if (column < 0 || column == removeColumn())
        return;
    const auto less = [this, column](const Row &a, const Row &b) {
        if (column == 0)
            return a.from < b.from;
        if (column == 1)
            return a.to < b.to;
        if (m_extra == ExtraColumn::Percent)
            return a.percent < b.percent;
        return a.text.localeAwareCompare(b.text) < 0;
    };
    QList<Row> sorted = rows();
    std::stable_sort(sorted.begin(), sorted.end(), [&](const Row &a, const Row &b) {
        return order == Qt::AscendingOrder ? less(a, b) : less(b, a);
    });
    setRows(sorted);
}

void PeriodTable::addNewRow()
{
    // A new workload starts the day after the previous workload ends.
    // Other periods (vacations, other projects) start today by default.
    QDate from = QDate::currentDate();
    const QList<Row> existing = rows();
    if (m_extra == ExtraColumn::Percent && !existing.isEmpty())
        from = existing.last().to.addDays(1);

    Row row;
    row.from = from;
    row.to = (m_extra == ExtraColumn::Percent) ? from.addYears(1).addDays(-1) : from;
    appendRow(row);
    m_table->scrollToBottom();
    m_table->cellWidget(m_table->rowCount() - 1, 0)->setFocus();
}

void PeriodTable::removeRowOf(QWidget *button)
{
    for (int r = 0; r < m_table->rowCount(); ++r) {
        if (m_table->cellWidget(r, removeColumn()) == button) {
            m_table->removeRow(r);
            return;
        }
    }
}

QList<PeriodTable::Row> PeriodTable::rows() const
{
    QList<Row> result;
    for (int r = 0; r < m_table->rowCount(); ++r) {
        Row row;
        row.from = qobject_cast<QDateEdit *>(m_table->cellWidget(r, 0))->date();
        row.to = qobject_cast<QDateEdit *>(m_table->cellWidget(r, 1))->date();
        if (m_extra == ExtraColumn::Percent)
            row.percent = qobject_cast<QSpinBox *>(m_table->cellWidget(r, 2))->value();
        else if (m_extra == ExtraColumn::Text)
            row.text = qobject_cast<QLineEdit *>(m_table->cellWidget(r, 2))->text().trimmed();
        result.append(row);
    }
    std::sort(result.begin(), result.end(),
              [](const Row &a, const Row &b) { return a.from < b.from; });
    return result;
}

bool PeriodTable::validate(QString *errorMessage) const
{
    const QList<Row> all = rows();
    for (const Row &row : all) {
        if (row.to < row.from) {
            *errorMessage = tr("Das Enddatum %1 liegt vor dem Startdatum %2.")
                                .arg(row.to.toString("dd.MM.yyyy"),
                                     row.from.toString("dd.MM.yyyy"));
            return false;
        }
    }
    if (!m_allowOverlap) {
        for (int i = 1; i < all.size(); ++i) {
            if (all[i].from <= all[i - 1].to) {
                *errorMessage = tr("Die Perioden ab %1 und ab %2 überschneiden sich.")
                                    .arg(all[i - 1].from.toString("dd.MM.yyyy"),
                                         all[i].from.toString("dd.MM.yyyy"));
                return false;
            }
        }
    }
    return true;
}
