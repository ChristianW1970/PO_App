#pragma once

#include "EditDialog.h"

class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QTableWidget;

// An empty id creates a new item.
class EpicDialog : public EditDialog
{
    Q_OBJECT

public:
    EpicDialog(ProjectData &data, const QString &id, QWidget *parent = nullptr);

protected:
    bool validate() override;
    void store() override;

private:
    void editStory(const QString &storyId);
    void refreshStories();
    void updateTotals();

    Epic m_epic;
    QLineEdit *m_name;
    QPlainTextEdit *m_description;
    QDoubleSpinBox *m_estimate;
    QTableWidget *m_stories;
    QLabel *m_total;
    QLabel *m_rest;
};
