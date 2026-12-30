#include "ProjectData.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

#include <algorithm>

namespace {

QString text(const char *source)
{
    return QCoreApplication::translate("ProjectData", source);
}

template <typename T>
QJsonArray toArray(const QList<T> &list)
{
    QJsonArray array;
    for (const T &item : list)
        array.append(item.toJson());
    return array;
}

template <typename T>
QList<T> fromArray(const QJsonValue &value)
{
    QList<T> list;
    const QJsonArray array = value.toArray();
    for (const QJsonValue &v : array)
        list.append(T::fromJson(v.toObject()));
    return list;
}

template <typename T>
void removeByIds(QList<T> &list, const QStringList &ids)
{
    list.removeIf([&](const T &item) { return ids.contains(item.id); });
}

void clearReferences(QList<Story> &stories, QString Story::*member, const QStringList &ids)
{
    for (Story &story : stories) {
        if (ids.contains(story.*member))
            (story.*member).clear();
    }
}

// Reads a JSON object that must contain an array with one of the given keys.
bool readJson(const QString &path, const QStringList &keys, QJsonObject *root,
              QString *errorMessage)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *errorMessage = file.errorString();
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        *errorMessage = text("Ungültiges JSON: %1").arg(parseError.errorString());
        return false;
    }
    *root = doc.object();
    if (std::none_of(keys.begin(), keys.end(),
                     [&](const QString &key) { return root->value(key).isArray(); })) {
        *errorMessage = text("Die Datei hat nicht das erwartete Format.");
        return false;
    }
    return true;
}

bool writeJson(const QString &path, const QJsonObject &root, QString *errorMessage)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    // QSaveFile writes atomically, so a crash never leaves a half-written file.
    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        if (file.commit())
            return true;
    }
    *errorMessage = file.errorString();
    return false;
}

} // namespace

void ProjectData::removeEpics(const QStringList &ids)
{
    removeByIds(epics, ids);
    clearReferences(stories, &Story::epicId, ids);
    for (Release &release : releases)
        release.epicIds.removeIf([&](const QString &id) { return ids.contains(id); });
}

void ProjectData::removeStories(const QStringList &ids)
{
    removeByIds(stories, ids);
}

void ProjectData::removeSprints(const QStringList &ids)
{
    removeByIds(sprints, ids);
    clearReferences(stories, &Story::sprintId, ids);
}

void ProjectData::removeSkills(const QStringList &ids)
{
    removeByIds(skills, ids);
    clearReferences(stories, &Story::skillId, ids);
    for (Developer &dev : developers)
        dev.skillIds.removeIf([&](const QString &id) { return ids.contains(id); });
}

void ProjectData::removeStoryStatuses(const QStringList &ids)
{
    const StoryStatus fallback = storyStatuses.first();
    removeByIds(storyStatuses, ids);
    if (storyStatuses.isEmpty())
        storyStatuses = {fallback};
    for (Story &story : stories) {
        if (ids.contains(story.statusId))
            story.statusId = storyStatuses.first().id;
    }
}

void ProjectData::removeReleases(const QStringList &ids)
{
    removeByIds(releases, ids);
}

int ProjectData::developerCount(DeveloperStatus status) const
{
    return int(std::count_if(developers.begin(), developers.end(),
                             [status](const Developer &d) { return d.status == status; }));
}

int ProjectData::epicStoryPoints(const QString &epicId) const
{
    int sum = 0;
    for (const Story &story : stories) {
        if (story.epicId == epicId)
            sum += story.effort;
    }
    return sum;
}

void ProjectData::sort()
{
    std::stable_sort(developers.begin(), developers.end(),
                     [](const Developer &a, const Developer &b) {
                         const int byLast = a.lastName.compare(b.lastName, Qt::CaseInsensitive);
                         if (byLast != 0)
                             return byLast < 0;
                         return a.firstName.compare(b.firstName, Qt::CaseInsensitive) < 0;
                     });
    std::stable_sort(sprints.begin(), sprints.end(),
                     [](const Sprint &a, const Sprint &b) { return a.number < b.number; });
    std::stable_sort(releases.begin(), releases.end(),
                     [](const Release &a, const Release &b) { return a.date < b.date; });
    std::stable_sort(skills.begin(), skills.end(), [](const Skill &a, const Skill &b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });
}

bool ProjectData::sameAs(const ProjectData &other) const
{
    return projectToJson() == other.projectToJson()
           && developersToJson() == other.developersToJson()
           && skillsToJson() == other.skillsToJson()
           && storyStatusesToJson() == other.storyStatusesToJson();
}

QJsonObject ProjectData::projectToJson() const
{
    return {{"version", kFileFormatVersion},
            {"epics", toArray(epics)},
            {"stories", toArray(stories)},
            {"sprints", toArray(sprints)},
            {"releases", toArray(releases)}};
}

// The key differs from the one in old project files, so that this file cannot
// be opened as a project by mistake.
QJsonObject ProjectData::developersToJson() const
{
    return {{"version", 1}, {"developerList", toArray(developers)}};
}

QJsonObject ProjectData::skillsToJson() const
{
    return {{"version", 1}, {"skills", toArray(skills)}};
}

QJsonObject ProjectData::storyStatusesToJson() const
{
    return {{"version", 1}, {"storyStatuses", toArray(storyStatuses)}};
}

// File versions:
//   1  developers only, with weekly absences
//   2  weekly absences removed; epics, stories, sprints and one release added
//   3  stories have a name and whole story points; several releases
//   4  developers moved to a file of their own; epics have a name, stories a status
bool ProjectData::load(const QString &path, QString *errorMessage, int *fileVersion)
{
    QJsonObject root;
    if (!readJson(path, {"epics", "developers"}, &root, errorMessage))
        return false;
    // Saving with this version would drop data it does not know.
    const int version = root["version"].toInt(1);
    if (version > kFileFormatVersion) {
        *errorMessage = text("Die Datei stammt aus einer neueren Version der PO_App.");
        return false;
    }
    epics = fromArray<Epic>(root["epics"]);
    stories = fromArray<Story>(root["stories"]);
    sprints = fromArray<Sprint>(root["sprints"]);
    releases = fromArray<Release>(root["releases"]);
    if (version == 2) {
        const Release single = Release::fromJson(root["release"].toObject());
        if (single.date.isValid())
            releases = {single};
    }
    if (version < 4)
        mergeDevelopers(fromArray<Developer>(root["developers"]));
    sort();
    if (fileVersion)
        *fileVersion = version;
    return true;
}

void ProjectData::mergeDevelopers(const QList<Developer> &fromProject)
{
    const QList<Developer> known = developers;
    for (const Developer &dev : fromProject) {
        if (find(known, dev.id))
            continue;
        // The same person may have been entered in several projects.
        const auto same = std::find_if(known.begin(), known.end(), [&](const Developer &other) {
            return other.displayName().compare(dev.displayName(), Qt::CaseInsensitive) == 0;
        });
        if (same == known.end()) {
            developers.append(dev);
            continue;
        }
        for (Story &story : stories) {
            if (story.developerId == dev.id)
                story.developerId = same->id;
        }
    }
}

bool ProjectData::save(const QString &path, QString *errorMessage) const
{
    return writeJson(path, projectToJson(), errorMessage);
}

bool ProjectData::loadDevelopers(const QString &path, QString *errorMessage)
{
    QJsonObject root;
    if (!readJson(path, {"developerList"}, &root, errorMessage))
        return false;
    developers = fromArray<Developer>(root["developerList"]);
    sort();
    return true;
}

bool ProjectData::saveDevelopers(const QString &path, QString *errorMessage) const
{
    return writeJson(path, developersToJson(), errorMessage);
}

bool ProjectData::loadStoryStatuses(const QString &path, QString *errorMessage)
{
    QJsonObject root;
    if (!readJson(path, {"storyStatuses"}, &root, errorMessage))
        return false;
    const QList<StoryStatus> loaded = fromArray<StoryStatus>(root["storyStatuses"]);
    if (loaded.isEmpty()) {
        *errorMessage = text("Die Liste ist leer.");
        return false;
    }
    storyStatuses = loaded;
    return true;
}

bool ProjectData::saveStoryStatuses(const QString &path, QString *errorMessage) const
{
    return writeJson(path, storyStatusesToJson(), errorMessage);
}

bool ProjectData::loadSkills(const QString &path, QString *errorMessage)
{
    QJsonObject root;
    if (!readJson(path, {"skills"}, &root, errorMessage))
        return false;
    skills = fromArray<Skill>(root["skills"]);
    sort();
    return true;
}

bool ProjectData::saveSkills(const QString &path, QString *errorMessage) const
{
    return writeJson(path, skillsToJson(), errorMessage);
}
