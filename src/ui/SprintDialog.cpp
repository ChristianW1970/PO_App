#include "SprintDialog.h"

#include "StoryDialog.h"
#include "Widgets.h"

#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHash>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

SprintDialog::SprintDialog(ProjectData &data, const QString &id, QWidget *parent)
    : EditDialog(data, id.isEmpty() ? tr("Sprint erstellen") : tr("Sprint bearbeiten"), parent)
{
    if (const Sprint *sprint = ProjectData::find(m_data.sprints, id)) {
        m_sprint = *sprint;
    } else {
        // Suggest the next number and a review two weeks after the previous one.
        m_sprint.id = newId();
        m_sprint.reviewDate = QDate::currentDate().addDays(14);
        if (!m_data.sprints.isEmpty()) {
            const Sprint &last = *std::max_element(
                m_data.sprints.cbegin(), m_data.sprints.cend(),
                [](const Sprint &a, const Sprint &b) { return a.number < b.number; });
            m_sprint.number = last.number + 1;
            if (last.reviewDate.isValid())
                m_sprint.reviewDate = last.reviewDate.addDays(14);
        }
    }

    m_number = new QSpinBox;
    m_number->setRange(1, 9999);
    m_number->setValue(m_sprint.number);
    m_reviewDate = createDateEdit(m_sprint.reviewDate.isValid() ? m_sprint.reviewDate
                                                                : QDate::currentDate());
    m_reviewEffort = createEffortSpin(m_sprint.reviewEffort, tr(" Tage"));

    m_stories = new QListWidget;
    m_stories->setToolTip(tr("Doppelklick öffnet die Story"));
    QStringList assigned;
    for (const Story &story : std::as_const(m_data.stories)) {
        if (story.sprintId == m_sprint.id)
            assigned << story.id;
    }
    fillStories(assigned);
    connect(m_stories, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *item) { editStory(item->data(Qt::UserRole).toString()); });

    auto *newStory = new QPushButton(tr("Neue S&tory..."));
    newStory->setObjectName("newStory");
    connect(newStory, &QPushButton::clicked, this, [this] { editStory(QString()); });

    auto *form = new QFormLayout;
    form->addRow(tr("&Nummer:"), m_number);
    form->addRow(tr("&Datum Sprintreview:"), m_reviewDate);
    form->addRow(tr("Auf&wand Sprintreview:"), m_reviewEffort);
    content()->addLayout(form);
    content()->addWidget(new QLabel(tr("Stories, welche in diesem Sprint abzuschliessen sind:")));
    content()->addWidget(m_stories);
    content()->addWidget(newStory, 0, Qt::AlignLeft);
    resize(560, 460);
}

void SprintDialog::fillStories(const QStringList &checkedIds)
{
    m_stories->clear();
    for (const Story &story : std::as_const(m_data.stories)) {
        QString label = QString("%1 (%2 SP)").arg(story.name).arg(story.effort);
        const Sprint *other = ProjectData::find(m_data.sprints, story.sprintId);
        if (other && other->id != m_sprint.id)
            label += tr(" - bisher in Sprint %1").arg(other->number);
        addCheckItem(m_stories, label, story.id, checkedIds.contains(story.id));
    }
}

void SprintDialog::editStory(const QString &storyId)
{
    // A new story belongs to this sprint, so a new sprint has to be saved first.
    const bool isNew = storyId.isEmpty();
    if (isNew && !ProjectData::find(m_data.sprints, m_sprint.id) && !apply())
        return;

    QHash<QString, QString> sprintBefore;
    for (const Story &story : std::as_const(m_data.stories))
        sprintBefore.insert(story.id, story.sprintId);
    QStringList checked = checkedItemIds(m_stories);

    StoryDialog(m_data, storyId, this, QString(), isNew ? m_sprint.id : QString()).exec();

    // Keep check marks that are not applied yet, unless the story dialog has
    // just moved the story into or out of this sprint.
    for (const Story &story : std::as_const(m_data.stories)) {
        if (sprintBefore.value(story.id) == story.sprintId)
            continue;
        checked.removeAll(story.id);
        if (story.sprintId == m_sprint.id)
            checked << story.id;
    }
    fillStories(checked);
}

bool SprintDialog::validate()
{
    for (const Sprint &other : std::as_const(m_data.sprints)) {
        if (other.id != m_sprint.id && other.number == m_number->value())
            return fail(tr("Sprint %1 gibt es bereits.").arg(other.number), m_number);
    }
    return true;
}

void SprintDialog::store()
{
    m_sprint.number = m_number->value();
    m_sprint.reviewDate = m_reviewDate->date();
    m_sprint.reviewEffort = m_reviewEffort->value();
    ProjectData::upsert(m_data.sprints, m_sprint);

    const QStringList checked = checkedItemIds(m_stories);
    for (Story &story : m_data.stories) {
        if (checked.contains(story.id))
            story.sprintId = m_sprint.id;
        else if (story.sprintId == m_sprint.id)
            story.sprintId.clear();
    }
}
