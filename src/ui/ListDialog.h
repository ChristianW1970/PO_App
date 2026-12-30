#pragma once

#include "EditDialog.h"
#include "TableCell.h"

#include <functional>

class QPushButton;
class QTableWidget;

// Describes what a ListDialog shows and how its items are changed.
struct ListSpec {
    struct Row {
        QString id;
        QList<TableCell> cells;
    };

    // Additional action on all checked items.
    struct Action {
        QString name; // object name of the button
        QString text;
        std::function<void(ProjectData &, const QStringList &ids)> run;
    };

    QString title;
    QStringList headers;
    // Column that identifies an item, e.g. when asking before removing it.
    int nameColumn = 0;
    std::function<QList<Row>(const ProjectData &)> rows;
    // Opens the edit dialog; an empty id creates a new item.
    std::function<void(ProjectData &, const QString &id, QWidget *parent)> edit;
    // Not set if the items must not be removed.
    std::function<void(ProjectData &, const QStringList &ids)> remove;
    // Additional remark in the confirmation before removing.
    QString removeHint;
    bool canCreate = true;
    QList<Action> actions;
};

// List of items that are picked via checkboxes and can be created, updated or removed.
class ListDialog : public EditDialog
{
    Q_OBJECT

public:
    ListDialog(ProjectData &data, const ListSpec &spec, QWidget *parent = nullptr);

protected:
    void store() override;

private:
    using Change = std::function<void(ProjectData &)>;

    void refresh();
    void addPending(const Change &change);
    void updateButtons();
    QStringList checkedIds() const;
    void edit(const QString &id);
    void removeChecked();

    ListSpec m_spec;
    // Removals and other actions that are not applied yet.
    QList<Change> m_pending;
    QTableWidget *m_table;
    QPushButton *m_updateButton;
    // Remove and the additional actions: enabled if any item is checked.
    QList<QPushButton *> m_multiButtons;
};
