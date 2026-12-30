#include "StoryDialog.h"

#include "Widgets.h"

#include <QComboBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

StoryDialog::StoryDialog(ProjectData &data, const QString &id, QWidget *parent,
                         const QString &fixedEpicId, const QString &fixedSprintId)
    : EditDialog(data, id.isEmpty() ? tr("Story erstellen") : tr("Story bearbeiten"), parent)
{
    if (const Story *story = ProjectData::find(m_data.stories, id))
        m_story = *story;
    else {
        m_story.id = newId();
        m_story.statusId = m_data.storyStatuses.first().id;
    }
    if (!fixedEpicId.isEmpty())
        m_story.epicId = fixedEpicId;
    if (!fixedSprintId.isEmpty())
        m_story.sprintId = fixedSprintId;

    m_name = new QLineEdit(m_story.name);
    m_name->setObjectName("name");
    m_description = createDescriptionEdit(m_story.description);
    m_effort = new QSpinBox;
    m_effort->setRange(0, 9999);
    m_effort->setSuffix(tr(" SP"));
    m_effort->setValue(m_story.effort);

    m_status = new QComboBox;
    m_status->setObjectName("status");
    for (const StoryStatus &status : std::as_const(m_data.storyStatuses))
        m_status->addItem(status.name, status.id);
    selectReference(m_status, m_story.statusId);

    m_epic = createReferenceCombo("epic");
    for (const Epic &epic : std::as_const(m_data.epics))
        m_epic->addItem(epic.name, epic.id);
    selectReference(m_epic, m_story.epicId);
    m_epic->setEnabled(fixedEpicId.isEmpty());

    m_sprint = createReferenceCombo("sprint");
    for (const Sprint &sprint : std::as_const(m_data.sprints))
        m_sprint->addItem(tr("Sprint %1").arg(sprint.number), sprint.id);
    selectReference(m_sprint, m_story.sprintId);
    m_sprint->setEnabled(fixedSprintId.isEmpty());

    m_skill = createReferenceCombo("skill");
    for (const Skill &skill : std::as_const(m_data.skills))
        m_skill->addItem(skill.name, skill.id);
    selectReference(m_skill, m_story.skillId);

    m_developer = createReferenceCombo("developer");
    m_developer->setToolTip(tr("Aktive Entwickler, welche über den Fachbereich verfügen"));
    m_wantedDeveloperId = m_story.developerId;
    fillDevelopers();
    connect(m_skill, &QComboBox::currentIndexChanged, this, &StoryDialog::fillDevelopers);
    connect(m_developer, &QComboBox::currentIndexChanged, this,
            [this] { m_wantedDeveloperId = m_developer->currentData().toString(); });

    auto *form = new QFormLayout;
    form->addRow(tr("&Name:"), m_name);
    form->addRow(tr("&Beschreibung:"), m_description);
    form->addRow(tr("Auf&wand:"), m_effort);
    form->addRow(tr("S&tatus:"), m_status);
    form->addRow(tr("E&pic:"), m_epic);
    form->addRow(tr("&Sprint:"), m_sprint);
    form->addRow(tr("&Fachbereich:"), m_skill);
    form->addRow(tr("Entwick&ler:"), m_developer);
    content()->addLayout(form);
    resize(520, 370);
}

// Offers the active developers who have the skill of the story.
void StoryDialog::fillDevelopers()
{
    const QSignalBlocker blocker(m_developer);
    const QString skillId = m_skill->currentData().toString();
    // An assignment that is already saved stays visible as long as the skill is
    // not changed, so that editing a story does not silently drop its developer.
    const bool keepSaved = skillId == m_story.skillId;

    m_developer->clear();
    m_developer->addItem("-", QString());
    for (const Developer &dev : std::as_const(m_data.developers)) {
        const bool hasSkill = skillId.isEmpty() || dev.skillIds.contains(skillId);
        if (dev.status == DeveloperStatus::Active && hasSkill) {
            m_developer->addItem(dev.displayName(), dev.id);
        } else if (keepSaved && dev.id == m_story.developerId) {
            QString reason = tr("Fachbereich fehlt");
            if (dev.status == DeveloperStatus::Inactive)
                reason = tr("inaktiv");
            else if (dev.status == DeveloperStatus::Retired)
                reason = tr("ausgeschieden");
            m_developer->addItem(QString("%1 (%2)").arg(dev.displayName(), reason), dev.id);
        }
    }

    if (keepSaved && m_wantedDeveloperId == m_story.developerId)
        selectReference(m_developer, m_wantedDeveloperId);
    else
        m_developer->setCurrentIndex(qMax(0, m_developer->findData(m_wantedDeveloperId)));
}

bool StoryDialog::validate()
{
    if (m_name->text().trimmed().isEmpty())
        return fail(tr("Bitte einen Namen eingeben."), m_name);
    return true;
}

void StoryDialog::store()
{
    m_story.name = m_name->text().trimmed();
    m_story.description = m_description->toPlainText().trimmed();
    m_story.effort = m_effort->value();
    m_story.statusId = m_status->currentData().toString();
    m_story.epicId = m_epic->currentData().toString();
    m_story.sprintId = m_sprint->currentData().toString();
    m_story.developerId = m_developer->currentData().toString();
    m_story.skillId = m_skill->currentData().toString();
    ProjectData::upsert(m_data.stories, m_story);
}
