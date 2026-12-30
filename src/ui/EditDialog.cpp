#include "EditDialog.h"

#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

EditDialog::EditDialog(ProjectData &data, const QString &title, QWidget *parent)
    : QDialog(parent), m_data(data), m_content(new QVBoxLayout)
{
    setWindowTitle(title);

    // Pass changes of nested dialogs on to the main window, which saves them.
    if (auto *outer = qobject_cast<EditDialog *>(parent))
        connect(this, &EditDialog::applied, outer, &EditDialog::applied);

    auto *applyButton = new QPushButton(tr("&Apply"));
    auto *cancelButton = new QPushButton(tr("&Cancel"));
    auto *enterButton = new QPushButton(tr("&Enter"));
    applyButton->setObjectName("apply");
    cancelButton->setObjectName("cancel");
    enterButton->setObjectName("enter");
    enterButton->setDefault(true);
    connect(applyButton, &QPushButton::clicked, this, &EditDialog::apply);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(enterButton, &QPushButton::clicked, this, &EditDialog::accept);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(applyButton);
    buttons->addWidget(cancelButton);
    buttons->addWidget(enterButton);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(m_content);
    layout->addLayout(buttons);
}

bool EditDialog::apply()
{
    if (!validate())
        return false;
    const ProjectData before = m_data;
    store();
    m_data.sort();
    if (!m_data.sameAs(before))
        emit applied();
    return true;
}

void EditDialog::accept()
{
    if (apply())
        QDialog::accept();
}

bool EditDialog::fail(const QString &message, QWidget *field)
{
    QMessageBox::warning(this, windowTitle(), message);
    if (field)
        field->setFocus();
    return false;
}
