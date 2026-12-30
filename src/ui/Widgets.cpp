#include "Widgets.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDoubleSpinBox>
#include <QPlainTextEdit>

QPlainTextEdit *createDescriptionEdit(const QString &text)
{
    auto *edit = new QPlainTextEdit(text);
    edit->setObjectName("description");
    edit->setTabChangesFocus(true);
    edit->setMaximumHeight(100);
    return edit;
}

QDoubleSpinBox *createEffortSpin(double value, const QString &suffix)
{
    auto *spin = new QDoubleSpinBox;
    spin->setRange(0, 9999);
    spin->setDecimals(1);
    spin->setSingleStep(0.5);
    spin->setSuffix(suffix);
    spin->setValue(value);
    return spin;
}

// The first entry always means "not assigned".
QComboBox *createReferenceCombo(const char *objectName)
{
    auto *combo = new QComboBox;
    combo->setObjectName(objectName);
    combo->addItem("-", QString());
    return combo;
}

void selectReference(QComboBox *combo, const QString &id)
{
    int index = combo->findData(id);
    if (index < 0) {
        // Keep references that cannot be resolved, e.g. skills of another PC.
        combo->addItem(QCoreApplication::translate("Widgets", "(unbekannt)"), id);
        index = combo->count() - 1;
    }
    combo->setCurrentIndex(index);
}

