#pragma once

#include <QDate>
#include <QJsonObject>
#include <QString>
#include <QStringList>

// Field of expertise ("Fachbereich"). Kept in its own file, independent of projects.
struct Skill {
    QString id;
    QString name;
    QString description;

    QJsonObject toJson() const;
    static Skill fromJson(const QJsonObject &obj);
};

// Epic and feature are the same thing: effort view vs. product view.
struct Epic {
    QString id;
    QString name;
    QString description;
    double estimate = 0; // total effort in story points (1 point = 1 day)

    QJsonObject toJson() const;
    static Epic fromJson(const QJsonObject &obj);
};

// Step in the life of a story. Kept in its own file, independent of projects.
// The order of the list is the order of the workflow.
struct StoryStatus {
    QString id;
    QString name;
    QString description;

    QJsonObject toJson() const;
    static StoryStatus fromJson(const QJsonObject &obj);
};

// Used until the user changes the list. The ids equal the names because project
// files contained the names before the list could be edited.
QList<StoryStatus> defaultStoryStatuses();

// Relations are stored here only; epics and sprints look up their stories.
// An empty id means "not assigned".
struct Story {
    QString id;
    QString name;
    QString description;
    int effort = 1; // story points
    QString epicId;
    QString sprintId;
    QString developerId;
    QString skillId;
    QString statusId = QStringLiteral("Initial");

    QJsonObject toJson() const;
    static Story fromJson(const QJsonObject &obj);
};

// A sprint always includes the sprint review that closes it.
struct Sprint {
    QString id;
    int number = 1;
    QDate reviewDate;
    double reviewEffort = 1; // days

    QJsonObject toJson() const;
    static Sprint fromJson(const QJsonObject &obj);
};

// Production release: milestone at which a new version goes live.
struct Release {
    QString id;
    QDate date;
    QStringList epicIds;

    QJsonObject toJson() const;
    static Release fromJson(const QJsonObject &obj);
};

// First line of a description.
QString shortText(const QString &description);
