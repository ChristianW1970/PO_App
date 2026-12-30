#include "Developer.h"

#include <QJsonArray>

namespace {

QJsonObject periodToJson(const Period &p)
{
    return QJsonObject{{"from", p.from.toString(Qt::ISODate)},
                       {"to", p.to.toString(Qt::ISODate)}};
}

Period periodFromJson(const QJsonObject &obj)
{
    return Period{QDate::fromString(obj.value("from").toString(), Qt::ISODate),
                  QDate::fromString(obj.value("to").toString(), Qt::ISODate)};
}

// Values in the files, in the order of the enum.
const QStringList kStatusKeys{"active", "inactive", "retired"};

DeveloperStatus statusFromJson(const QJsonObject &obj)
{
    const auto index = kStatusKeys.indexOf(obj.value("status").toString());
    if (index >= 0)
        return DeveloperStatus(index);
    // Older files have a flag or, before that, no information at all.
    return obj.value("active").toBool(true) ? DeveloperStatus::Active : DeveloperStatus::Inactive;
}

} // namespace

QString Developer::displayName() const
{
    if (firstName.isEmpty())
        return lastName;
    return lastName + ", " + firstName;
}

int Developer::workloadAt(const QDate &date) const
{
    for (const Workload &w : workloads) {
        if (w.period.contains(date))
            return w.percent;
    }
    return -1;
}

QJsonObject Developer::toJson() const
{
    QJsonArray workloadArray;
    for (const Workload &w : workloads) {
        QJsonObject o = periodToJson(w.period);
        o.insert("percent", w.percent);
        workloadArray.append(o);
    }

    QJsonArray vacationArray;
    for (const Period &p : vacations)
        vacationArray.append(periodToJson(p));

    QJsonArray otherArray;
    for (const OtherProjectAssignment &a : otherProjects) {
        QJsonObject o = periodToJson(a.period);
        o.insert("project", a.project);
        otherArray.append(o);
    }

    return QJsonObject{{"id", id},
                       {"lastName", lastName},
                       {"firstName", firstName},
                       {"status", kStatusKeys.at(int(status))},
                       {"workloads", workloadArray},
                       {"skillIds", QJsonArray::fromStringList(skillIds)},
                       {"vacations", vacationArray},
                       {"otherProjects", otherArray}};
}

Developer Developer::fromJson(const QJsonObject &obj)
{
    Developer dev;
    dev.id = obj.value("id").toString();
    dev.lastName = obj.value("lastName").toString();
    dev.firstName = obj.value("firstName").toString();
    // Files written before first and last name were separated only have "name":
    // keep it as last name so no data is lost; the user can split it in the dialog.
    if (!obj.contains("lastName"))
        dev.lastName = obj.value("name").toString();
    dev.status = statusFromJson(obj);

    const QJsonArray workloadArray = obj.value("workloads").toArray();
    for (const QJsonValue &v : workloadArray) {
        const QJsonObject o = v.toObject();
        dev.workloads.append(Workload{periodFromJson(o), o.value("percent").toInt(100)});
    }

    const QJsonArray vacationArray = obj.value("vacations").toArray();
    for (const QJsonValue &v : vacationArray)
        dev.vacations.append(periodFromJson(v.toObject()));

    const QJsonArray otherArray = obj.value("otherProjects").toArray();
    for (const QJsonValue &v : otherArray) {
        const QJsonObject o = v.toObject();
        dev.otherProjects.append(
            OtherProjectAssignment{periodFromJson(o), o.value("project").toString()});
    }

    const QJsonArray skillArray = obj.value("skillIds").toArray();
    for (const QJsonValue &v : skillArray)
        dev.skillIds << v.toString();

    return dev;
}
