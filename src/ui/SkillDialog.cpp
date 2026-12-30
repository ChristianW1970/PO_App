#include "SkillDialog.h"

#include "Widgets.h"

#include <QFormLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QVBoxLayout>

SkillDialog::SkillDialog(ProjectData &data, const QString &id, QWidget *parent)
    : EditDialog(data, id.isEmpty() ? tr("Fachbereich erstellen") : tr("Fachbereich bearbeiten"),
                 parent)
{
    if (const Skill *skill = ProjectData::find(m_data.skills, id))
        m_skill = *skill;
    else
        m_skill.id = newId();

    m_name = new QLineEdit(m_skill.name);
    m_description = createDescriptionEdit(m_skill.description);
    auto *form = new QFormLayout;
    form->addRow(tr("&Name:"), m_name);
    form->addRow(tr("&Beschreibung:"), m_description);
    content()->addLayout(form);
    resize(460, 220);
}

bool SkillDialog::validate()
{
    const QString name = m_name->text().trimmed();
    if (name.isEmpty())
        return fail(tr("Bitte einen Namen eingeben."), m_name);
    for (const Skill &other : std::as_const(m_data.skills)) {
        if (other.id != m_skill.id && other.name.compare(name, Qt::CaseInsensitive) == 0)
            return fail(tr("Diesen Fachbereich gibt es bereits."), m_name);
    }
    return true;
}

void SkillDialog::store()
{
    m_skill.name = m_name->text().trimmed();
    m_skill.description = m_description->toPlainText().trimmed();
    ProjectData::upsert(m_data.skills, m_skill);
}
