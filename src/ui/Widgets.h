#pragma once

#include <QDateEdit>
#include <QListWidget>
#include <QString>
#include <QStringList>
#include <QUuid>

// Small helpers shared by the dialogs.

inline QString newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

inline QDateEdit *createDateEdit(const QDate &date)
{
    auto *edit = new QDateEdit(date);
    edit->setDisplayFormat("dd.MM.yyyy");
    edit->setCalendarPopup(true);
    return edit;
}

inline void addCheckItem(QListWidget *list, const QString &text, const QString &id, bool checked)
{
    auto *item = new QListWidgetItem(text, list);
    item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
    item->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
    item->setData(Qt::UserRole, id);
}

inline QStringList checkedItemIds(const QListWidget *list)
{
    QStringList ids;
    for (int i = 0; i < list->count(); ++i) {
        if (list->item(i)->checkState() == Qt::Checked)
            ids << list->item(i)->data(Qt::UserRole).toString();
    }
    return ids;
}

class QComboBox;
class QDoubleSpinBox;
class QPlainTextEdit;

QPlainTextEdit *createDescriptionEdit(const QString &text);
QDoubleSpinBox *createEffortSpin(double value, const QString &suffix);

// Combo box for a reference to another item; the first entry means "not assigned".
QComboBox *createReferenceCombo(const char *objectName);
void selectReference(QComboBox *combo, const QString &id);
