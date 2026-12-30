#include "Planning.h"

#include <QJsonArray>
#include <QUuid>

#include <cmath>

namespace {

// Epics up to file version 3 and stories up to version 2 had no name:
// use the first line of the description instead.
void readNameAndDescription(const QJsonObject &obj, QString *name, QString *description)
{
    *name = obj["name"].toString();
    *description = obj["description"].toString();
    if (!obj.contains("name")) {
        *name = shortText(*description);
        *description = description->section('\n', 1).trimmed();
    }
}

} // namespace

QList<StoryStatus> defaultStoryStatuses()
{
    QList<StoryStatus> list;
    for (const char *name : {"Initial", "Rejected", "Ready", "In Progress", "Tested", "Approved"})
        list.append({name, name, {}});
    return list;
}

QJsonObject StoryStatus::toJson() const
{
    return {{"id", id}, {"name", name}, {"description", description}};
}

StoryStatus StoryStatus::fromJson(const QJsonObject &obj)
{
    return {obj["id"].toString(), obj["name"].toString(), obj["description"].toString()};
}

QJsonObject Skill::toJson() const
{
    return {{"id", id}, {"name", name}, {"description", description}};
}

Skill Skill::fromJson(const QJsonObject &obj)
{
    return {obj["id"].toString(), obj["name"].toString(), obj["description"].toString()};
}

QJsonObject Epic::toJson() const
{
    return {{"id", id}, {"name", name}, {"description", description}, {"estimate", estimate}};
}

Epic Epic::fromJson(const QJsonObject &obj)
{
    Epic epic;
    epic.id = obj["id"].toString();
    readNameAndDescription(obj, &epic.name, &epic.description);
    epic.estimate = obj["estimate"].toDouble();
    return epic;
}

QJsonObject Story::toJson() const
{
    return {{"id", id},
            {"name", name},
            {"description", description},
            {"effort", effort},
            {"epicId", epicId},
            {"sprintId", sprintId},
            {"developerId", developerId},
            {"skillId", skillId},
            {"status", statusId}};
}

Story Story::fromJson(const QJsonObject &obj)
{
    Story story;
    story.id = obj["id"].toString();
    readNameAndDescription(obj, &story.name, &story.description);
    // Up to version 2 fractions were allowed: round up to keep enough time.
    story.effort = int(std::ceil(obj["effort"].toDouble()));
    story.epicId = obj["epicId"].toString();
    story.sprintId = obj["sprintId"].toString();
    story.developerId = obj["developerId"].toString();
    story.skillId = obj["skillId"].toString();
    // Stories had no status up to version 3: keep the default.
    story.statusId = obj["status"].toString(story.statusId);
    return story;
}

QJsonObject Sprint::toJson() const
{
    return {{"id", id},
            {"number", number},
            {"review", QJsonObject{{"date", reviewDate.toString(Qt::ISODate)},
                                   {"effort", reviewEffort}}}};
}

Sprint Sprint::fromJson(const QJsonObject &obj)
{
    const QJsonObject review = obj["review"].toObject();
    return {obj["id"].toString(), obj["number"].toInt(1),
            QDate::fromString(review["date"].toString(), Qt::ISODate),
            review["effort"].toDouble(1)};
}

QJsonObject Release::toJson() const
{
    return {{"id", id},
            {"date", date.toString(Qt::ISODate)},
            {"epicIds", QJsonArray::fromStringList(epicIds)}};
}

Release Release::fromJson(const QJsonObject &obj)
{
    Release release;
    // Up to version 2 there was a single release without id.
    release.id = obj["id"].toString(QUuid::createUuid().toString(QUuid::WithoutBraces));
    release.date = QDate::fromString(obj["date"].toString(), Qt::ISODate);
    const QJsonArray ids = obj["epicIds"].toArray();
    for (const QJsonValue &v : ids)
        release.epicIds << v.toString();
    return release;
}

QString shortText(const QString &description)
{
    return description.section('\n', 0, 0);
}
