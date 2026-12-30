#include "EpicDialog.h"

#include "StoryDialog.h"
#include "TableCell.h"
#include "Widgets.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

EpicDialog::EpicDialog(ProjectData &data, const QString &id, QWidget *parent)
    : EditDialog(data,
                 id.isEmpty() ? tr("Epic/Feature erstellen") : tr("Epic/Feature bearbeiten"),
                 parent)
{
    if (const Epic *epic = ProjectData::find(m_data.epics, id))
        m_epic = *epic;
    else
        m_epic.id = newId();

    m_name = new QLineEdit(m_epic.name);
    m_name->setObjectName("name");
    m_description = createDescriptionEdit(m_epic.description);
    m_estimate = createEffortSpin(m_epic.estimate, tr(" SP"));
    m_total = new QLabel;
    m_total->setObjectName("total");
    m_rest = new QLabel;
    m_rest->setObjectName("rest");
    connect(m_estimate, &QDoubleSpinBox::valueChanged, this, &EpicDialog::updateTotals);

    auto *form = new QFormLayout;
    form->addRow(tr("Na&me:"), m_name);
    form->addRow(tr("&Beschreibung:"), m_description);
    form->addRow(tr("&Geschätzter Totalaufwand:"), m_estimate);
    form->addRow(tr("Total Aufwand aller Stories:"), m_total);
    form->addRow(tr("Rest:"), m_rest);

    m_stories = new QTableWidget;
    setUpTable(m_stories, {tr("Story"), tr("Aufwand [SP]"), tr("Sprint"), tr("Entwickler")}, 0);
    m_stories->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_stories->setToolTip(tr("Doppelklick öffnet die Story"));
    connect(m_stories, &QTableWidget::cellDoubleClicked, this,
            [this](int row) { editStory(m_stories->item(row, 0)->data(Qt::UserRole).toString()); });

    auto *newStory = new QPushButton(tr("&Neue Story..."));
    newStory->setObjectName("newStory");
    connect(newStory, &QPushButton::clicked, this, [this] { editStory(QString()); });

    content()->addLayout(form);
    content()->addWidget(m_stories);
    content()->addWidget(newStory, 0, Qt::AlignLeft);
    refreshStories();
    resize(680, 500);
}

void EpicDialog::editStory(const QString &storyId)
{
    // A story can only refer to a saved epic, so save a new one first.
    if (!ProjectData::find(m_data.epics, m_epic.id) && !apply())
        return;
    StoryDialog(m_data, storyId, this, m_epic.id).exec();
    refreshStories();
}

void EpicDialog::refreshStories()
{
    m_stories->setSortingEnabled(false);
    m_stories->setRowCount(0);
    for (const Story &story : std::as_const(m_data.stories)) {
        if (story.epicId != m_epic.id)
            continue;
        const int r = m_stories->rowCount();
        m_stories->insertRow(r);
        const Sprint *sprint = ProjectData::find(m_data.sprints, story.sprintId);
        const Developer *dev = ProjectData::find(m_data.developers, story.developerId);
        QTableWidgetItem *first = createTableItem(story.name);
        first->setData(Qt::UserRole, story.id);
        m_stories->setItem(r, 0, first);
        m_stories->setItem(r, 1, createTableItem(TableCell::number(story.effort)));
        m_stories->setItem(r, 2,
                           createTableItem(sprint ? TableCell::number(sprint->number)
                                                  : TableCell(QString())));
        m_stories->setItem(r, 3, createTableItem(dev ? dev->displayName() : QString()));
    }
    m_stories->setSortingEnabled(true);
    updateTotals();
}

void EpicDialog::updateTotals()
{
    const int total = m_data.epicStoryPoints(m_epic.id);
    const double rest = m_estimate->value() - total;
    m_total->setText(tr("%1 SP").arg(total));
    m_rest->setText(tr("%1 SP").arg(rest));
    // The stories need more than estimated.
    m_rest->setStyleSheet(rest < 0 ? "color: #c00000; font-weight: bold;" : "");
}

bool EpicDialog::validate()
{
    if (m_name->text().trimmed().isEmpty())
        return fail(tr("Bitte einen Namen eingeben."), m_name);
    return true;
}

void EpicDialog::store()
{
    m_epic.name = m_name->text().trimmed();
    m_epic.description = m_description->toPlainText().trimmed();
    m_epic.estimate = m_estimate->value();
    ProjectData::upsert(m_data.epics, m_epic);
}
