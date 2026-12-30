#pragma once

#include "Developer.h"
#include "Planning.h"

#include <QList>
#include <QString>

// All data of one project plus the project-independent lists.
class ProjectData
{
public:
    QList<Epic> epics;
    QList<Story> stories;
    QList<Sprint> sprints;
    QList<Release> releases;

    // Shared by all projects and stored in separate files.
    QList<Developer> developers;
    QList<Skill> skills;
    // Never empty; new stories start with the first status.
    QList<StoryStatus> storyStatuses = defaultStoryStatuses();

    // Lookup by id; returns nullptr if the id is empty or unknown.
    template <typename T>
    static const T *find(const QList<T> &list, const QString &id)
    {
        for (const T &item : list) {
            if (item.id == id)
                return &item;
        }
        return nullptr;
    }

    // Replaces the item with the same id or appends it.
    template <typename T>
    static void upsert(QList<T> &list, const T &item)
    {
        for (T &existing : list) {
            if (existing.id == item.id) {
                existing = item;
                return;
            }
        }
        list.append(item);
    }

    // Removing an item also clears the references to it. Stories survive the
    // removal of their epic or sprint as unassigned stories.
    void removeEpics(const QStringList &ids);
    void removeStories(const QStringList &ids);
    void removeSprints(const QStringList &ids);
    void removeSkills(const QStringList &ids);
    // The stories concerned get the first remaining status. One status always
    // remains, even if all are to be removed.
    void removeStoryStatuses(const QStringList &ids);
    void removeReleases(const QStringList &ids);

    int developerCount(DeveloperStatus status) const;
    // Sum of the story points of all stories of an epic.
    int epicStoryPoints(const QString &epicId) const;

    void sort();
    bool sameAs(const ProjectData &other) const;

    // Version of the project files written by save().
    static constexpr int kFileFormatVersion = 4;

    // All return false and fill errorMessage on failure.
    // Loading or saving a project does not touch the shared lists.
    // Exception: developers in a project file up to version 3 are added.
    bool load(const QString &path, QString *errorMessage, int *fileVersion = nullptr);
    bool save(const QString &path, QString *errorMessage) const;
    bool loadDevelopers(const QString &path, QString *errorMessage);
    bool saveDevelopers(const QString &path, QString *errorMessage) const;
    bool loadSkills(const QString &path, QString *errorMessage);
    bool saveSkills(const QString &path, QString *errorMessage) const;
    bool loadStoryStatuses(const QString &path, QString *errorMessage);
    bool saveStoryStatuses(const QString &path, QString *errorMessage) const;

    QJsonObject projectToJson() const;
    QJsonObject developersToJson() const;
    QJsonObject skillsToJson() const;
    QJsonObject storyStatusesToJson() const;

private:
    void mergeDevelopers(const QList<Developer> &fromProject);
};
