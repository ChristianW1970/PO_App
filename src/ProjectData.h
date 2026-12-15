#pragma once

#include "Developer.h"

#include <QList>
#include <QString>

// All data of one PO_App file. Stories, sprints etc. will be added later.
class ProjectData
{
public:
    QList<Developer> developers;

    void clear() { developers.clear(); }

    // Index of the developer with the given id, or -1.
    int indexOfDeveloper(const QString &id) const;
    int developerCount(bool active) const;
    void sortDevelopersByName();

    // Both return false and fill errorMessage on failure.
    bool load(const QString &path, QString *errorMessage);
    bool save(const QString &path, QString *errorMessage) const;
};
