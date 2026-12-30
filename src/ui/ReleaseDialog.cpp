#include "ReleaseDialog.h"

#include "EpicDialog.h"
#include "SprintDialog.h"
#include "Widgets.h"

#include <QDateEdit>
#include <QFormLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

ReleaseDialog::ReleaseDialog(ProjectData &data, const QString &id, QWidget *parent)
    : EditDialog(data,
                 id.isEmpty() ? tr("Production-Release erstellen")
                              : tr("Production-Release bearbeiten"),
                 parent)
{
    if (const Release *release = ProjectData::find(m_data.releases, id)) {
        m_release = *release;
    } else {
        m_release.id = newId();
        m_release.date = QDate::currentDate();
    }

    m_date = createDateEdit(m_release.date.isValid() ? m_release.date : QDate::currentDate());

    m_epics = new QListWidget;
    m_epics->setObjectName("epics");
    m_epics->setToolTip(tr("Doppelklick öffnet das Feature"));
    fillEpics(m_release.epicIds);
    connect(m_epics, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *item) { editEpic(item->data(Qt::UserRole).toString()); });
    auto *newEpic = new QPushButton(tr("Neues &Feature..."));
    newEpic->setObjectName("newEpic");
    connect(newEpic, &QPushButton::clicked, this, [this] { editEpic(QString()); });

    m_sprints = new QListWidget;
    m_sprints->setObjectName("sprints");
    m_sprints->setToolTip(tr("Doppelklick öffnet den Sprint"));
    fillSprints();
    connect(m_sprints, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *item) { editSprint(item->data(Qt::UserRole).toString()); });
    auto *newSprint = new QPushButton(tr("Neuer &Sprint..."));
    newSprint->setObjectName("newSprint");
    connect(newSprint, &QPushButton::clicked, this, [this] { editSprint(QString()); });

    auto *form = new QFormLayout;
    form->addRow(tr("&Datum:"), m_date);
    content()->addLayout(form);
    content()->addWidget(new QLabel(tr("Features dieses Production-Release:")));
    content()->addWidget(m_epics);
    content()->addWidget(newEpic, 0, Qt::AlignLeft);
    content()->addWidget(new QLabel(tr("Alle Sprints des Projekts:")));
    content()->addWidget(m_sprints);
    content()->addWidget(newSprint, 0, Qt::AlignLeft);
    resize(520, 540);
}

void ReleaseDialog::fillEpics(const QStringList &checkedIds)
{
    m_epics->clear();
    for (const Epic &epic : std::as_const(m_data.epics))
        addCheckItem(m_epics, epic.name, epic.id, checkedIds.contains(epic.id));
}

void ReleaseDialog::fillSprints()
{
    m_sprints->clear();
    for (const Sprint &sprint : std::as_const(m_data.sprints)) {
        auto *item = new QListWidgetItem(
            tr("Sprint %1 - Review am %2")
                .arg(sprint.number)
                .arg(sprint.reviewDate.isValid() ? sprint.reviewDate.toString("dd.MM.yyyy") : "-"),
            m_sprints);
        item->setData(Qt::UserRole, sprint.id);
    }
}

void ReleaseDialog::editEpic(const QString &epicId)
{
    QStringList checked = checkedItemIds(m_epics);
    QStringList known;
    for (const Epic &epic : std::as_const(m_data.epics))
        known << epic.id;

    EpicDialog(m_data, epicId, this).exec();

    // A feature created here belongs to this release.
    for (const Epic &epic : std::as_const(m_data.epics)) {
        if (!known.contains(epic.id))
            checked << epic.id;
    }
    fillEpics(checked);
}

void ReleaseDialog::editSprint(const QString &sprintId)
{
    SprintDialog(m_data, sprintId, this).exec();
    fillSprints();
}

void ReleaseDialog::store()
{
    m_release.date = m_date->date();
    m_release.epicIds = checkedItemIds(m_epics);
    ProjectData::upsert(m_data.releases, m_release);
}
