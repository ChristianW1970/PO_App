#pragma once

#include "ProjectData.h"

#include <QDialog>

class QVBoxLayout;

// Base of all dialogs. Provides the three mandatory buttons:
//   Apply  - save the changes, keep the dialog open
//   Cancel - drop all changes since the last Apply and close
//   Enter  - save the changes and close
//
// All dialogs work on the same project data. Until Apply, changes only exist in
// the input fields of the dialog. What was saved in a nested dialog therefore
// stays saved, no matter how the surrounding dialogs are closed.
class EditDialog : public QDialog
{
    Q_OBJECT

public:
    EditDialog(ProjectData &data, const QString &title, QWidget *parent = nullptr);

    void accept() override;

signals:
    // The project data was changed by this dialog or by one nested in it.
    void applied();

protected:
    // Checks the input; tells the user what is wrong and returns false on errors.
    virtual bool validate() { return true; }
    // Writes the input fields to m_data.
    virtual void store() = 0;

    bool apply();
    bool fail(const QString &message, QWidget *field = nullptr);
    QVBoxLayout *content() const { return m_content; }

    ProjectData &m_data;

private:
    QVBoxLayout *m_content;
};
