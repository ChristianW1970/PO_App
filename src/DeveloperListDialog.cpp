#include "DeveloperListDialog.h"

#include "DeveloperDialog.h"
#include "ProjectData.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QUuid>
#include <QVBoxLayout>

#include <algorithm>

namespace {

enum Column { ColLastName, ColFirstName, ColWorkload, ColFreeDays, ColVacations, ColOtherProjects, ColCount };

QString weeklyAbsenceSummary(const Developer &dev)
{
    static const char *const shortNames[7] = {"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"};
    QStringList parts;
    for (int i = 0; i < 7; ++i) {
        const DayAbsence &a = dev.weeklyAbsence[i];
        if (a.morning && a.afternoon)
            parts << QString::fromLatin1(shortNames[i]);
        else if (a.morning)
            parts << QString::fromLatin1(shortNames[i]) + " (VM)";
        else if (a.afternoon)
            parts << QString::fromLatin1(shortNames[i]) + " (NM)";
    }
    return parts.isEmpty() ? QStringLiteral("-") : parts.join(", ");
}

// Number of periods that are current or lie in the future.
int upcomingCount(const QList<Period> &periods)
{
    const QDate today = QDate::currentDate();
    return int(std::count_if(periods.begin(), periods.end(),
                             [&](const Period &p) { return p.to >= today; }));
}

} // namespace

DeveloperListDialog::DeveloperListDialog(ProjectData &data, bool showActive, QWidget *parent)
    : QDialog(parent), m_data(data), m_showActive(showActive)
{
    setWindowTitle(showActive ? tr("Aktive Entwickler") : tr("Inaktive Entwickler"));

    m_table = new QTableWidget(0, ColCount, this);
    m_table->setHorizontalHeaderLabels({tr("Name"), tr("Vorname"), tr("Pensum heute"), tr("Freie Wochentage"),
                                        tr("Ferien (aktuell/kuenftig)"),
                                        tr("Andere Projekte (aktuell/kuenftig)")});
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionMode(QAbstractItemView::NoSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(ColLastName, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(ColFirstName, QHeaderView::Stretch);

    connect(m_table, &QTableWidget::itemChanged, this, &DeveloperListDialog::updateButtons);
    // Double-click opens the update dialog of that row directly.
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int row) {
        if (const QTableWidgetItem *item = m_table->item(row, ColLastName))
            updateDeveloper(item->data(Qt::UserRole).toString());
    });

    auto *buttonLayout = new QHBoxLayout;
    if (showActive) {
        // New developers start as active, so creating them belongs to this list.
        m_newButton = new QPushButton(tr("&Neu..."));
        connect(m_newButton, &QPushButton::clicked, this, &DeveloperListDialog::newDeveloper);
        buttonLayout->addWidget(m_newButton);
    }
    m_updateButton = new QPushButton(tr("&Update..."));
    m_removeButton = new QPushButton(tr("&Remove"));
    m_toggleButton = new QPushButton(showActive ? tr("&Deactivate") : tr("&Activate"));
    auto *closeButton = new QPushButton(tr("&Schliessen"));

    connect(m_updateButton, &QPushButton::clicked, this, &DeveloperListDialog::updateChecked);
    connect(m_removeButton, &QPushButton::clicked, this, &DeveloperListDialog::removeChecked);
    connect(m_toggleButton, &QPushButton::clicked, this,
            &DeveloperListDialog::toggleActiveChecked);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

    buttonLayout->addWidget(m_updateButton);
    buttonLayout->addWidget(m_removeButton);
    buttonLayout->addWidget(m_toggleButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(closeButton);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_table);
    layout->addLayout(buttonLayout);

    refresh();
    resize(860, 420);
}

void DeveloperListDialog::refresh()
{
    const QSignalBlocker blocker(m_table);
    const QDate today = QDate::currentDate();

    m_table->setRowCount(0);
    for (const Developer &dev : std::as_const(m_data.developers)) {
        if (dev.active != m_showActive)
            continue;

        const int r = m_table->rowCount();
        m_table->insertRow(r);

        // The checkbox and the developer id live in the last name column.
        auto *nameItem = new QTableWidgetItem(dev.lastName);
        nameItem->setFlags(nameItem->flags() | Qt::ItemIsUserCheckable);
        nameItem->setCheckState(Qt::Unchecked);
        nameItem->setData(Qt::UserRole, dev.id);
        m_table->setItem(r, ColLastName, nameItem);
        m_table->setItem(r, ColFirstName, new QTableWidgetItem(dev.firstName));

        const int workload = dev.workloadAt(today);
        m_table->setItem(r, ColWorkload,
                         new QTableWidgetItem(workload < 0 ? QStringLiteral("-")
                                                          : QString::number(workload) + " %"));
        m_table->setItem(r, ColFreeDays, new QTableWidgetItem(weeklyAbsenceSummary(dev)));
        m_table->setItem(r, ColVacations,
                         new QTableWidgetItem(QString::number(upcomingCount(dev.vacations))));

        QList<Period> otherPeriods;
        for (const OtherProjectAssignment &o : dev.otherProjects)
            otherPeriods.append(o.period);
        m_table->setItem(r, ColOtherProjects,
                         new QTableWidgetItem(QString::number(upcomingCount(otherPeriods))));
    }
    updateButtons();
}

QStringList DeveloperListDialog::checkedIds() const
{
    QStringList ids;
    for (int r = 0; r < m_table->rowCount(); ++r) {
        const QTableWidgetItem *item = m_table->item(r, ColLastName);
        if (item && item->checkState() == Qt::Checked)
            ids << item->data(Qt::UserRole).toString();
    }
    return ids;
}

void DeveloperListDialog::updateButtons()
{
    const qsizetype count = checkedIds().size();
    m_updateButton->setEnabled(count == 1);
    m_removeButton->setEnabled(count >= 1);
    m_toggleButton->setEnabled(count >= 1);
}

void DeveloperListDialog::newDeveloper()
{
    Developer dev;
    dev.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    dev.active = true;
    // Weekends are free by default.
    dev.weeklyAbsence[5] = {true, true};
    dev.weeklyAbsence[6] = {true, true};

    DeveloperDialog dialog(dev, /*isNew*/ true, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    m_data.developers.append(dialog.developer());
    m_data.sortDevelopersByName();
    refresh();
    emit dataModified();
}

void DeveloperListDialog::updateDeveloper(const QString &id)
{
    const int index = m_data.indexOfDeveloper(id);
    if (index < 0)
        return;

    DeveloperDialog dialog(m_data.developers.at(index), /*isNew*/ false, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    m_data.developers[index] = dialog.developer();
    m_data.sortDevelopersByName();
    refresh();
    emit dataModified();
}

void DeveloperListDialog::updateChecked()
{
    const QStringList ids = checkedIds();
    if (ids.size() == 1)
        updateDeveloper(ids.first());
}

void DeveloperListDialog::removeChecked()
{
    const QStringList ids = checkedIds();
    if (ids.isEmpty())
        return;

    // Ask once for all selected developers.
    QStringList names;
    for (const QString &id : ids)
        names << m_data.developers.at(m_data.indexOfDeveloper(id)).displayName();
    const QString question =
        tr("Die folgenden %n Entwickler werden komplett aus dem System entfernt:", nullptr,
           int(ids.size()))
        + "\n\n- " + names.join("\n- ") + "\n\n" + tr("Fortfahren?");
    if (QMessageBox::question(this, tr("Entwickler entfernen"), question) != QMessageBox::Yes)
        return;

    for (const QString &id : ids)
        m_data.developers.removeAt(m_data.indexOfDeveloper(id));
    refresh();
    emit dataModified();
}

void DeveloperListDialog::toggleActiveChecked()
{
    const QStringList ids = checkedIds();
    if (ids.isEmpty())
        return;

    for (const QString &id : ids)
        m_data.developers[m_data.indexOfDeveloper(id)].active = !m_showActive;
    refresh();
    emit dataModified();
}
