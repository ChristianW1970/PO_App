#include "StoryStatusDialog.h"

#include "Widgets.h"

#include <QFormLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QVBoxLayout>

StoryStatusDialog::StoryStatusDialog(ProjectData &data, const QString &id, QWidget *parent)
    : EditDialog(data, id.isEmpty() ? tr("Story-Status erstellen") : tr("Story-Status bearbeiten"),
                 parent)
{
    if (const StoryStatus *status = ProjectData::find(m_data.storyStatuses, id))
        m_status = *status;
    else
        m_status.id = newId();

    m_name = new QLineEdit(m_status.name);
    const int index = currentIndex();
    const int count = int(m_data.storyStatuses.size());
    m_position = new QSpinBox;
    m_position->setRange(1, index == count ? count + 1 : count);
    m_position->setValue(index + 1);
    m_position->setToolTip(tr("Neue Stories beginnen mit dem Status an Position 1"));
    m_description = createDescriptionEdit(m_status.description);

    auto *form = new QFormLayout;
    form->addRow(tr("&Name:"), m_name);
    form->addRow(tr("&Position:"), m_position);
    form->addRow(tr("&Beschreibung:"), m_description);
    content()->addLayout(form);
    resize(460, 250);
}

int StoryStatusDialog::currentIndex() const
{
    int index = 0;
    while (index < m_data.storyStatuses.size() && m_data.storyStatuses[index].id != m_status.id)
        ++index;
    return index;
}

bool StoryStatusDialog::validate()
{
    const QString name = m_name->text().trimmed();
    if (name.isEmpty())
        return fail(tr("Bitte einen Namen eingeben."), m_name);
    for (const StoryStatus &other : std::as_const(m_data.storyStatuses)) {
        if (other.id != m_status.id && other.name.compare(name, Qt::CaseInsensitive) == 0)
            return fail(tr("Diesen Status gibt es bereits."), m_name);
    }
    return true;
}

void StoryStatusDialog::store()
{
    m_status.name = m_name->text().trimmed();
    m_status.description = m_description->toPlainText().trimmed();

    QList<StoryStatus> &list = m_data.storyStatuses;
    const int index = currentIndex();
    if (index < list.size())
        list.removeAt(index);
    list.insert(qMin(qsizetype(m_position->value() - 1), list.size()), m_status);
}
