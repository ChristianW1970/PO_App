#pragma once

#include "EditDialog.h"

class QLineEdit;
class QPlainTextEdit;
class QSpinBox;

// An empty id creates a new item.
class StoryStatusDialog : public EditDialog
{
    Q_OBJECT

public:
    StoryStatusDialog(ProjectData &data, const QString &id, QWidget *parent = nullptr);

protected:
    bool validate() override;
    void store() override;

private:
    // Index in the list; the size of the list if the status is not saved yet.
    int currentIndex() const;

    StoryStatus m_status;
    QLineEdit *m_name;
    QSpinBox *m_position;
    QPlainTextEdit *m_description;
};
