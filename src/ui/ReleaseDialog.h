#pragma once

#include "EditDialog.h"

class QDateEdit;
class QListWidget;

// Edits a production release. An empty id creates a new item.
class ReleaseDialog : public EditDialog
{
    Q_OBJECT

public:
    ReleaseDialog(ProjectData &data, const QString &id, QWidget *parent = nullptr);

protected:
    void store() override;

private:
    void fillEpics(const QStringList &checkedIds);
    void fillSprints();
    void editEpic(const QString &epicId);
    void editSprint(const QString &sprintId);

    Release m_release;
    QDateEdit *m_date;
    QListWidget *m_epics;
    QListWidget *m_sprints;
};
