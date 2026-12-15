#pragma once

#include <QDialog>
#include <QList>
#include <QString>

class ProjectData;
class QPushButton;
class QTableWidget;

// Lists either the active or the inactive developers. Developers are picked
// via checkboxes and can be updated, removed or (de)activated.
class DeveloperListDialog : public QDialog
{
    Q_OBJECT

public:
    DeveloperListDialog(ProjectData &data, bool showActive, QWidget *parent = nullptr);

signals:
    // Emitted whenever the developer data was changed.
    void dataModified();

private:
    void refresh();
    void updateButtons();
    QStringList checkedIds() const;

    void newDeveloper();
    void updateDeveloper(const QString &id);
    void updateChecked();
    void removeChecked();
    void toggleActiveChecked();

    ProjectData &m_data;
    bool m_showActive;
    QTableWidget *m_table;
    QPushButton *m_newButton = nullptr;
    QPushButton *m_updateButton;
    QPushButton *m_removeButton;
    QPushButton *m_toggleButton;
};
