#pragma once

#include <QDate>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

// Date range with inclusive bounds.
struct Period {
    QDate from;
    QDate to;

    bool contains(const QDate &date) const { return date >= from && date <= to; }
};

// Workload (in percent) that is valid during a given period.
struct Workload {
    Period period;
    int percent = 100;
};

// Period during which the developer works on another project.
struct OtherProjectAssignment {
    Period period;
    QString project;
};

// Developers are never deleted; those who have left the company are "Retired".
enum class DeveloperStatus { Active, Inactive, Retired };

struct Developer {
    QString id;
    QString lastName;
    QString firstName;
    DeveloperStatus status = DeveloperStatus::Active;
    QList<Workload> workloads;
    QStringList skillIds;
    QList<Period> vacations;
    QList<OtherProjectAssignment> otherProjects;

    // "Lastname, Firstname" for messages and lists.
    QString displayName() const;

    // Returns the workload valid at the given date, or -1 if none is defined.
    int workloadAt(const QDate &date) const;

    QJsonObject toJson() const;
    static Developer fromJson(const QJsonObject &obj);
};
