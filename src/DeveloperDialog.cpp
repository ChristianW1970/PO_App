#include "DeveloperDialog.h"

#include "PeriodTable.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QTabWidget>
#include <QVBoxLayout>

DeveloperDialog::DeveloperDialog(const Developer &developer, bool isNew, QWidget *parent)
    : QDialog(parent), m_developer(developer)
{
    setWindowTitle(isNew ? tr("Neuer Entwickler") : tr("Entwickler bearbeiten"));

    m_lastName = new QLineEdit(developer.lastName);
    m_firstName = new QLineEdit(developer.firstName);
    auto *form = new QFormLayout;
    form->addRow(tr("&Name:"), m_lastName);
    form->addRow(tr("&Vorname:"), m_firstName);

    m_workloads = new PeriodTable(PeriodTable::ExtraColumn::Percent, tr("Pensum"),
                                  /*allowOverlap*/ false, tr("Pensum &hinzufuegen"));
    m_vacations = new PeriodTable(PeriodTable::ExtraColumn::None, QString(),
                                  /*allowOverlap*/ true, tr("Ferien &hinzufuegen"));
    m_otherProjects = new PeriodTable(PeriodTable::ExtraColumn::Text, tr("Projekt"),
                                      /*allowOverlap*/ true, tr("Periode &hinzufuegen"));

    QList<PeriodTable::Row> workloadRows;
    for (const Workload &w : developer.workloads)
        workloadRows.append({w.period.from, w.period.to, w.percent, {}});
    m_workloads->setRows(workloadRows);

    QList<PeriodTable::Row> vacationRows;
    for (const Period &p : developer.vacations)
        vacationRows.append({p.from, p.to, 100, {}});
    m_vacations->setRows(vacationRows);

    QList<PeriodTable::Row> otherRows;
    for (const OtherProjectAssignment &a : developer.otherProjects)
        otherRows.append({a.period.from, a.period.to, 100, a.project});
    m_otherProjects->setRows(otherRows);

    m_tabs = new QTabWidget;
    m_tabs->addTab(m_workloads, tr("&1 Arbeitspensen"));
    m_tabs->addTab(createAbsenceTab(), tr("&2 Freie Wochentage"));
    m_tabs->addTab(m_vacations, tr("&3 Ferien"));
    m_tabs->addTab(m_otherProjects, tr("&4 Andere Projekte"));

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &DeveloperDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &DeveloperDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(m_tabs);
    layout->addWidget(buttons);

    resize(680, 460);
}

QWidget *DeveloperDialog::createAbsenceTab()
{
    static const char *const dayNames[7] = {
        QT_TR_NOOP("Montag"),  QT_TR_NOOP("Dienstag"), QT_TR_NOOP("Mittwoch"),
        QT_TR_NOOP("Donnerstag"), QT_TR_NOOP("Freitag"), QT_TR_NOOP("Samstag"),
        QT_TR_NOOP("Sonntag")};

    auto *page = new QWidget;
    auto *grid = new QGridLayout;
    grid->addWidget(new QLabel(tr("<b>Vormittag</b>")), 0, 1, Qt::AlignCenter);
    grid->addWidget(new QLabel(tr("<b>Nachmittag</b>")), 0, 2, Qt::AlignCenter);

    for (int i = 0; i < 7; ++i) {
        m_morning[i] = new QCheckBox;
        m_afternoon[i] = new QCheckBox;
        m_morning[i]->setChecked(m_developer.weeklyAbsence[i].morning);
        m_afternoon[i]->setChecked(m_developer.weeklyAbsence[i].afternoon);
        grid->addWidget(new QLabel(tr(dayNames[i])), i + 1, 0);
        grid->addWidget(m_morning[i], i + 1, 1, Qt::AlignCenter);
        grid->addWidget(m_afternoon[i], i + 1, 2, Qt::AlignCenter);
    }
    grid->setColumnStretch(3, 1);

    auto *layout = new QVBoxLayout(page);
    layout->addWidget(new QLabel(
        tr("Angekreuzte Halbtage arbeitet der Entwickler <b>nicht</b> fuer das Projekt.")));
    layout->addLayout(grid);
    layout->addStretch();
    return page;
}

void DeveloperDialog::accept()
{
    const QString lastName = m_lastName->text().trimmed();
    const QString firstName = m_firstName->text().trimmed();
    if (lastName.isEmpty()) {
        QMessageBox::warning(this, windowTitle(), tr("Bitte einen Namen eingeben."));
        m_lastName->setFocus();
        return;
    }
    if (firstName.isEmpty()) {
        QMessageBox::warning(this, windowTitle(), tr("Bitte einen Vornamen eingeben."));
        m_firstName->setFocus();
        return;
    }

    const std::array<std::pair<PeriodTable *, QString>, 3> tables{{
        {m_workloads, tr("Arbeitspensen")},
        {m_vacations, tr("Ferien")},
        {m_otherProjects, tr("Andere Projekte")},
    }};
    for (const auto &[table, title] : tables) {
        QString error;
        if (!table->validate(&error)) {
            m_tabs->setCurrentWidget(table);
            QMessageBox::warning(this, windowTitle(), title + ": " + error);
            return;
        }
    }

    m_developer.lastName = lastName;
    m_developer.firstName = firstName;

    m_developer.workloads.clear();
    for (const PeriodTable::Row &row : m_workloads->rows())
        m_developer.workloads.append(Workload{{row.from, row.to}, row.percent});

    for (int i = 0; i < 7; ++i) {
        m_developer.weeklyAbsence[i].morning = m_morning[i]->isChecked();
        m_developer.weeklyAbsence[i].afternoon = m_afternoon[i]->isChecked();
    }

    m_developer.vacations.clear();
    for (const PeriodTable::Row &row : m_vacations->rows())
        m_developer.vacations.append(Period{row.from, row.to});

    m_developer.otherProjects.clear();
    for (const PeriodTable::Row &row : m_otherProjects->rows())
        m_developer.otherProjects.append(OtherProjectAssignment{{row.from, row.to}, row.text});

    QDialog::accept();
}
