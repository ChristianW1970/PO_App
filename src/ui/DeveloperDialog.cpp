#include "DeveloperDialog.h"

#include "ListSpecs.h"
#include "PeriodTable.h"
#include "Widgets.h"

#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

DeveloperDialog::DeveloperDialog(ProjectData &data, const QString &id, QWidget *parent)
    : EditDialog(data, id.isEmpty() ? tr("Neuer Entwickler") : tr("Entwickler bearbeiten"),
                 parent)
{
    if (const Developer *dev = ProjectData::find(m_data.developers, id))
        m_developer = *dev;
    else
        m_developer.id = newId();
    for (const QString &skillId : std::as_const(m_developer.skillIds)) {
        if (!ProjectData::find(m_data.skills, skillId))
            m_unknownSkillIds << skillId;
    }

    m_lastName = new QLineEdit(m_developer.lastName);
    m_lastName->setObjectName("lastName");
    m_firstName = new QLineEdit(m_developer.firstName);
    m_firstName->setObjectName("firstName");
    auto *form = new QFormLayout;
    form->addRow(tr("&Name:"), m_lastName);
    form->addRow(tr("&Vorname:"), m_firstName);

    m_workloads = new PeriodTable(PeriodTable::ExtraColumn::Percent, tr("Pensum"),
                                  /*allowOverlap*/ false, tr("Pensum &hinzufügen"));
    m_vacations = new PeriodTable(PeriodTable::ExtraColumn::None, QString(),
                                  /*allowOverlap*/ true, tr("Ferien &hinzufügen"));
    m_otherProjects = new PeriodTable(PeriodTable::ExtraColumn::Text, tr("Projekt"),
                                      /*allowOverlap*/ true, tr("Periode &hinzufügen"));

    QList<PeriodTable::Row> workloadRows;
    for (const Workload &w : std::as_const(m_developer.workloads))
        workloadRows.append({w.period.from, w.period.to, w.percent, {}});
    m_workloads->setRows(workloadRows);

    QList<PeriodTable::Row> vacationRows;
    for (const Period &p : std::as_const(m_developer.vacations))
        vacationRows.append({p.from, p.to, 100, {}});
    m_vacations->setRows(vacationRows);

    QList<PeriodTable::Row> otherRows;
    for (const OtherProjectAssignment &a : std::as_const(m_developer.otherProjects))
        otherRows.append({a.period.from, a.period.to, 100, a.project});
    m_otherProjects->setRows(otherRows);

    m_tabs = new QTabWidget;
    m_tabs->addTab(m_workloads, tr("&1 Arbeitspensen"));
    m_tabs->addTab(m_vacations, tr("&2 Ferien"));
    m_tabs->addTab(m_otherProjects, tr("&3 Andere Projekte"));
    m_tabs->addTab(createSkillTab(), tr("&4 Fachbereiche"));

    content()->addLayout(form);
    content()->addWidget(m_tabs);
    resize(680, 460);
}

QWidget *DeveloperDialog::createSkillTab()
{
    m_skills = new QListWidget;
    fillSkills(m_developer.skillIds);
    auto *manageButton = new QPushButton(tr("&Fachbereiche verwalten..."));
    manageButton->setObjectName("manageSkills");
    connect(manageButton, &QPushButton::clicked, this, &DeveloperDialog::manageSkills);

    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(new QLabel(tr("Bereiche, in welchen der Entwickler viel Knowhow hat:")));
    layout->addWidget(m_skills);
    layout->addWidget(manageButton, 0, Qt::AlignLeft);
    return page;
}

void DeveloperDialog::fillSkills(const QStringList &checkedIds)
{
    m_skills->clear();
    for (const Skill &skill : std::as_const(m_data.skills))
        addCheckItem(m_skills, skill.name, skill.id, checkedIds.contains(skill.id));
}

void DeveloperDialog::manageSkills()
{
    const QStringList checked = checkedItemIds(m_skills);
    ListDialog(m_data, skillListSpec(), this).exec();
    fillSkills(checked);
}

bool DeveloperDialog::validate()
{
    if (m_lastName->text().trimmed().isEmpty())
        return fail(tr("Bitte einen Namen eingeben."), m_lastName);
    if (m_firstName->text().trimmed().isEmpty())
        return fail(tr("Bitte einen Vornamen eingeben."), m_firstName);

    for (PeriodTable *table : {m_workloads, m_vacations, m_otherProjects}) {
        QString error;
        if (!table->validate(&error)) {
            m_tabs->setCurrentWidget(table);
            return fail(error);
        }
    }
    return true;
}

void DeveloperDialog::store()
{
    m_developer.lastName = m_lastName->text().trimmed();
    m_developer.firstName = m_firstName->text().trimmed();

    m_developer.workloads.clear();
    for (const PeriodTable::Row &row : m_workloads->rows())
        m_developer.workloads.append(Workload{{row.from, row.to}, row.percent});

    m_developer.vacations.clear();
    for (const PeriodTable::Row &row : m_vacations->rows())
        m_developer.vacations.append(Period{row.from, row.to});

    m_developer.otherProjects.clear();
    for (const PeriodTable::Row &row : m_otherProjects->rows())
        m_developer.otherProjects.append(OtherProjectAssignment{{row.from, row.to}, row.text});

    m_developer.skillIds = checkedItemIds(m_skills) + m_unknownSkillIds;

    ProjectData::upsert(m_data.developers, m_developer);
}
