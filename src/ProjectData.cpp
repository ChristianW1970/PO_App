#include "ProjectData.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

#include <algorithm>

namespace {
constexpr int kFileFormatVersion = 1;
}

int ProjectData::indexOfDeveloper(const QString &id) const
{
    for (int i = 0; i < developers.size(); ++i) {
        if (developers.at(i).id == id)
            return i;
    }
    return -1;
}

int ProjectData::developerCount(bool active) const
{
    return int(std::count_if(developers.begin(), developers.end(),
                             [active](const Developer &d) { return d.active == active; }));
}

void ProjectData::sortDevelopersByName()
{
    std::sort(developers.begin(), developers.end(), [](const Developer &a, const Developer &b) {
        const int byLast = a.lastName.compare(b.lastName, Qt::CaseInsensitive);
        if (byLast != 0)
            return byLast < 0;
        return a.firstName.compare(b.firstName, Qt::CaseInsensitive) < 0;
    });
}

bool ProjectData::load(const QString &path, QString *errorMessage)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *errorMessage = file.errorString();
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        *errorMessage = QObject::tr("Ungueltiges JSON: %1").arg(parseError.errorString());
        return false;
    }

    const QJsonObject root = doc.object();
    QList<Developer> loaded;
    const QJsonArray devArray = root.value("developers").toArray();
    for (const QJsonValue &v : devArray)
        loaded.append(Developer::fromJson(v.toObject()));

    developers = loaded;
    return true;
}

bool ProjectData::save(const QString &path, QString *errorMessage) const
{
    QDir().mkpath(QFileInfo(path).absolutePath());

    QJsonArray devArray;
    for (const Developer &dev : developers)
        devArray.append(dev.toJson());

    const QJsonObject root{{"version", kFileFormatVersion}, {"developers", devArray}};

    // QSaveFile writes atomically, so a crash never leaves a half-written file.
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        *errorMessage = file.errorString();
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        *errorMessage = file.errorString();
        return false;
    }
    return true;
}
