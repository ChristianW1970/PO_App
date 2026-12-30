#pragma once

#include "EditDialog.h"

class QLineEdit;
class QPlainTextEdit;

// An empty id creates a new item.
class SkillDialog : public EditDialog
{
    Q_OBJECT

public:
    SkillDialog(ProjectData &data, const QString &id, QWidget *parent = nullptr);

protected:
    bool validate() override;
    void store() override;

private:
    Skill m_skill;
    QLineEdit *m_name;
    QPlainTextEdit *m_description;
};
