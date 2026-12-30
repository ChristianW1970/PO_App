#pragma once

#include "EditDialog.h"

class QDateEdit;
class QDoubleSpinBox;
class QListWidget;
class QSpinBox;

// Edits a sprint together with its sprint review. An empty id creates a new item.
class SprintDialog : public EditDialog
{
    Q_OBJECT

public:
    SprintDialog(ProjectData &data, const QString &id, QWidget *parent = nullptr);

protected:
    bool validate() override;
    void store() override;

private:
    void fillStories(const QStringList &checkedIds);
    void editStory(const QString &storyId);

    Sprint m_sprint;
    QSpinBox *m_number;
    QDateEdit *m_reviewDate;
    QDoubleSpinBox *m_reviewEffort;
    QListWidget *m_stories;
};
