#pragma once

#include "EditDialog.h"

class QComboBox;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;

// An empty id creates a new item.
class StoryDialog : public EditDialog
{
    Q_OBJECT

public:
    // A given epic or sprint is assigned to the story and cannot be changed.
    StoryDialog(ProjectData &data, const QString &id, QWidget *parent = nullptr,
                const QString &fixedEpicId = QString(), const QString &fixedSprintId = QString());

protected:
    bool validate() override;
    void store() override;

private:
    void fillDevelopers();

    Story m_story;
    // Last choice of the user; restored when the skill fits again.
    QString m_wantedDeveloperId;
    QLineEdit *m_name;
    QPlainTextEdit *m_description;
    QSpinBox *m_effort;
    QComboBox *m_status;
    QComboBox *m_epic;
    QComboBox *m_sprint;
    QComboBox *m_developer;
    QComboBox *m_skill;
};
