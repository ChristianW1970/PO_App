#include "Developer.h"

#include <QJsonArray>

namespace {

const char *const kDayKeys[7] = {"monday", "tuesday", "wednesday", "thursday",
                                 "friday", "saturday", "sunday"};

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

    QJsonObject absenceObj;
    for (int i = 0; i < 7; ++i) {
        absenceObj.insert(kDayKeys[i],
                          QJsonObject{{"morning", weeklyAbsence[i].morning},
                                      {"afternoon", weeklyAbsence[i].afternoon}});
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
                       {"active", active},
                       {"workloads", workloadArray},
                       {"weeklyAbsence", absenceObj},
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
    // Files written before the active flag existed treat everyone as active.
    dev.active = obj.value("active").toBool(true);

    const QJsonArray workloadArray = obj.value("workloads").toArray();
    for (const QJsonValue &v : workloadArray) {
        const QJsonObject o = v.toObject();
        dev.workloads.append(Workload{periodFromJson(o), o.value("percent").toInt(100)});
    }

    const QJsonObject absenceObj = obj.value("weeklyAbsence").toObject();
    for (int i = 0; i < 7; ++i) {
        const QJsonObject day = absenceObj.value(kDayKeys[i]).toObject();
        dev.weeklyAbsence[i].morning = day.value("morning").toBool();
        dev.weeklyAbsence[i].afternoon = day.value("afternoon").toBool();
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

    return dev;
}
