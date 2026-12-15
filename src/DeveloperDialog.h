#pragma once

#include "Developer.h"

#include <QDialog>

#include <array>

class PeriodTable;
class QCheckBox;
class QLineEdit;
class QTabWidget;

// Dialog to create or edit a single developer.
class DeveloperDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DeveloperDialog(const Developer &developer, bool isNew, QWidget *parent = nullptr);

    Developer developer() const { return m_developer; }

    void accept() override;

private:
    QWidget *createAbsenceTab();

    Developer m_developer;
    QLineEdit *m_lastName;
    QLineEdit *m_firstName;
    QTabWidget *m_tabs;
    PeriodTable *m_workloads;
    PeriodTable *m_vacations;
    PeriodTable *m_otherProjects;
    std::array<QCheckBox *, 7> m_morning{};
    std::array<QCheckBox *, 7> m_afternoon{};
};
