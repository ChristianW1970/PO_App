#pragma once

#include "EditDialog.h"

class PeriodTable;
class QLineEdit;
class QListWidget;
class QTabWidget;

// An empty id creates a new item.
class DeveloperDialog : public EditDialog
{
    Q_OBJECT

public:
    DeveloperDialog(ProjectData &data, const QString &id, QWidget *parent = nullptr);

protected:
    bool validate() override;
    void store() override;

private:
    QWidget *createSkillTab();
    void fillSkills(const QStringList &checkedIds);
    void manageSkills();

    Developer m_developer;
    // Skills that are not in the local list, e.g. of a project from another PC.
    QStringList m_unknownSkillIds;
    QLineEdit *m_lastName;
    QLineEdit *m_firstName;
    QTabWidget *m_tabs;
    PeriodTable *m_workloads;
    PeriodTable *m_vacations;
    PeriodTable *m_otherProjects;
    QListWidget *m_skills;
};
