#include "ListDialog.h"

#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

ListDialog::ListDialog(ProjectData &data, const ListSpec &spec, QWidget *parent)
    : EditDialog(data, spec.title, parent), m_spec(spec),
      m_table(new QTableWidget)
{
    setUpTable(m_table, spec.headers, spec.nameColumn);
    m_table->setSelectionMode(QAbstractItemView::NoSelection);
    connect(m_table, &QTableWidget::itemChanged, this, &ListDialog::updateButtons);
    connect(m_table, &QTableWidget::cellDoubleClicked, this,
            [this](int row) { edit(m_table->item(row, 0)->data(Qt::UserRole).toString()); });

    auto *buttons = new QHBoxLayout;
    if (spec.canCreate) {
        auto *newButton = new QPushButton(tr("&Neu..."));
        newButton->setObjectName("new");
        connect(newButton, &QPushButton::clicked, this, [this] { edit(QString()); });
        buttons->addWidget(newButton);
    }
    m_updateButton = new QPushButton(tr("&Update..."));
    m_updateButton->setObjectName("update");
    connect(m_updateButton, &QPushButton::clicked, this, [this] { edit(checkedIds().first()); });
    buttons->addWidget(m_updateButton);

    if (spec.remove) {
        auto *removeButton = new QPushButton(tr("&Remove"));
        removeButton->setObjectName("remove");
        connect(removeButton, &QPushButton::clicked, this, &ListDialog::removeChecked);
        m_multiButtons << removeButton;
    }
    for (const ListSpec::Action &action : spec.actions) {
        auto *button = new QPushButton(action.text);
        button->setObjectName(action.name);
        connect(button, &QPushButton::clicked, this, [this, run = action.run] {
            const QStringList ids = checkedIds();
            addPending([run, ids](ProjectData &data) { run(data, ids); });
        });
        m_multiButtons << button;
    }
    for (QPushButton *button : std::as_const(m_multiButtons))
        buttons->addWidget(button);
    buttons->addStretch();

    content()->addWidget(m_table);
    content()->addLayout(buttons);
    refresh();
    resize(860, 420);
}

void ListDialog::refresh()
{
    const QSignalBlocker blocker(m_table);
    // Show the data as it will be after the next Apply.
    ProjectData preview = m_data;
    for (const Change &change : std::as_const(m_pending))
        change(preview);
    const QList<ListSpec::Row> rows = m_spec.rows(preview);
    m_table->setSortingEnabled(false);
    m_table->setRowCount(int(rows.size()));
    for (int r = 0; r < rows.size(); ++r) {
        for (int c = 0; c < rows[r].cells.size(); ++c)
            m_table->setItem(r, c, createTableItem(rows[r].cells[c]));
        // The checkbox and the id live in the first column.
        QTableWidgetItem *first = m_table->item(r, 0);
        first->setFlags(first->flags() | Qt::ItemIsUserCheckable);
        first->setCheckState(Qt::Unchecked);
        first->setData(Qt::UserRole, rows[r].id);
    }
    m_table->setSortingEnabled(true);
    updateButtons();
}

void ListDialog::addPending(const Change &change)
{
    m_pending.append(change);
    refresh();
}

void ListDialog::store()
{
    for (const Change &change : std::as_const(m_pending))
        change(m_data);
    m_pending.clear();
}

QStringList ListDialog::checkedIds() const
{
    QStringList ids;
    for (int r = 0; r < m_table->rowCount(); ++r) {
        const QTableWidgetItem *item = m_table->item(r, 0);
        if (item->checkState() == Qt::Checked)
            ids << item->data(Qt::UserRole).toString();
    }
    return ids;
}

void ListDialog::updateButtons()
{
    const qsizetype count = checkedIds().size();
    m_updateButton->setEnabled(count == 1);
    for (QPushButton *button : std::as_const(m_multiButtons))
        button->setEnabled(count >= 1);
}

void ListDialog::edit(const QString &id)
{
    m_spec.edit(m_data, id, this);
    refresh();
}

void ListDialog::removeChecked()
{
    QStringList names;
    for (int r = 0; r < m_table->rowCount(); ++r) {
        if (m_table->item(r, 0)->checkState() == Qt::Checked)
            names << m_table->item(r, m_spec.nameColumn)->text();
    }
    // Ask once for all checked items.
    QString question = tr("Folgende Einträge (%1) entfernen?").arg(names.size()) + "\n\n- "
                       + names.join("\n- ");
    if (!m_spec.removeHint.isEmpty())
        question += "\n\n" + m_spec.removeHint;
    if (QMessageBox::question(this, windowTitle(), question) != QMessageBox::Yes)
        return;
    const QStringList ids = checkedIds();
    addPending([this, ids](ProjectData &data) { m_spec.remove(data, ids); });
}
