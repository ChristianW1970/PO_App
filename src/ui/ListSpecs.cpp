#include "ListSpecs.h"

#include "DeveloperDialog.h"
#include "EpicDialog.h"
#include "ReleaseDialog.h"
#include "SkillDialog.h"
#include "SprintDialog.h"
#include "StoryDialog.h"
#include "StoryStatusDialog.h"

#include <QCoreApplication>

namespace {

QString text(const char *source)
{
    return QCoreApplication::translate("ListSpecs", source);
}

QString periodText(const Period &period)
{
    const QString from = period.from.toString("dd.MM.yyyy");
    return period.from == period.to ? from
                                    : from + " - " + period.to.toString("dd.MM.yyyy");
}

// Sorted by the order of the list, i.e. by progress.
TableCell statusCell(const QString &id, const ProjectData &data)
{
    for (int i = 0; i < data.storyStatuses.size(); ++i) {
        if (data.storyStatuses[i].id == id)
            return {data.storyStatuses[i].name, i};
    }
    return {text("(unbekannt)"), -1};
}

// First name only, as long as this is unambiguous.
QString shortName(const Developer &dev, const ProjectData &data)
{
    for (const Developer &other : data.developers) {
        if (other.id != dev.id
            && other.firstName.compare(dev.firstName, Qt::CaseInsensitive) == 0)
            return dev.firstName + " " + dev.lastName;
    }
    return dev.firstName.isEmpty() ? dev.lastName : dev.firstName;
}

template <typename Dialog>
void openDialog(ProjectData &data, const QString &id, QWidget *parent)
{
    Dialog(data, id, parent).exec();
}

} // namespace

ListSpec developerListSpec(DeveloperStatus status)
{
    ListSpec spec;
    switch (status) {
    case DeveloperStatus::Active:
        spec.title = text("Aktive Entwickler");
        break;
    case DeveloperStatus::Inactive:
        spec.title = text("Inaktive Entwickler");
        break;
    case DeveloperStatus::Retired:
        spec.title = text("Ausgeschiedene Entwickler");
        break;
    }
    spec.headers = {text("Vorname"), text("Fachbereiche"), text("Pensum heute"),
                    text("Andere Projekte"), text("Ferien")};
    spec.rows = [status](const ProjectData &data) {
        QList<ListSpec::Row> rows;
        for (const Developer &dev : data.developers) {
            if (dev.status != status)
                continue;
            QStringList skills;
            for (const QString &id : dev.skillIds) {
                if (const Skill *skill = ProjectData::find(data.skills, id))
                    skills << skill->name;
            }
            QStringList projects;
            for (const OtherProjectAssignment &other : dev.otherProjects)
                projects << QString("%1 (%2)").arg(other.project, periodText(other.period));
            QStringList vacations;
            for (const Period &vacation : dev.vacations)
                vacations << periodText(vacation);
            const int workload = dev.workloadAt(QDate::currentDate());
            // One line per entry; vacations are sorted by their first day.
            rows.append(
                {dev.id,
                 {shortName(dev, data), skills.join('\n'),
                  TableCell(workload < 0 ? QString() : QString::number(workload) + " %", workload),
                  projects.join('\n'),
                  TableCell(vacations.join('\n'),
                            dev.vacations.isEmpty() ? QDate() : dev.vacations.first().from)}});
        }
        return rows;
    };
    spec.edit = openDialog<DeveloperDialog>;
    // New developers are active, so they are created in the active list only.
    spec.canCreate = status == DeveloperStatus::Active;
    // Developers are never removed, only moved to one of the other lists.
    const auto addMove = [&](DeveloperStatus target, const char *name, const QString &label) {
        if (target == status)
            return;
        spec.actions.append({name, label, [target](ProjectData &data, const QStringList &ids) {
                                 for (Developer &dev : data.developers) {
                                     if (ids.contains(dev.id))
                                         dev.status = target;
                                 }
                             }});
    };
    addMove(DeveloperStatus::Active, "activate", text("Ac&tivate"));
    addMove(DeveloperStatus::Inactive, "deactivate", text("&Deactivate"));
    addMove(DeveloperStatus::Retired, "retire", text("Aus&geschieden"));
    return spec;
}

ListSpec epicListSpec()
{
    ListSpec spec;
    spec.title = text("Epics / Features");
    spec.headers = {text("Name"), text("Geschätzt [SP]"), text("Summe Stories [SP]"),
                    text("Rest [SP]")};
    spec.rows = [](const ProjectData &data) {
        QList<ListSpec::Row> rows;
        for (const Epic &epic : data.epics) {
            const int total = data.epicStoryPoints(epic.id);
            rows.append({epic.id,
                         {epic.name, TableCell::number(epic.estimate), TableCell::number(total),
                          TableCell::number(epic.estimate - total)}});
        }
        return rows;
    };
    spec.edit = openDialog<EpicDialog>;
    spec.remove = [](ProjectData &data, const QStringList &ids) { data.removeEpics(ids); };
    spec.removeHint = text("Die zugehörigen Stories bleiben ohne Epic erhalten.");
    return spec;
}

ListSpec storyListSpec()
{
    ListSpec spec;
    spec.title = text("Stories");
    spec.headers = {text("Sprint"), text("Epic"), text("Name"), text("Status"),
                    text("Geschätzter Aufwand [SP]"), text("Fachbereich"), text("Entwickler")};
    spec.nameColumn = 2;
    spec.rows = [](const ProjectData &data) {
        QList<ListSpec::Row> rows;
        for (const Story &story : data.stories) {
            const Epic *epic = ProjectData::find(data.epics, story.epicId);
            const Sprint *sprint = ProjectData::find(data.sprints, story.sprintId);
            const Developer *dev = ProjectData::find(data.developers, story.developerId);
            const Skill *skill = ProjectData::find(data.skills, story.skillId);
            rows.append({story.id,
                         {sprint ? TableCell::number(sprint->number) : TableCell(QString()),
                          epic ? epic->name : QString(), story.name,
                          statusCell(story.statusId, data),
                          TableCell::number(story.effort), skill ? skill->name : QString(),
                          dev ? dev->displayName() : QString()}});
        }
        return rows;
    };
    spec.edit = [](ProjectData &data, const QString &id, QWidget *parent) {
        StoryDialog(data, id, parent).exec();
    };
    spec.remove = [](ProjectData &data, const QStringList &ids) { data.removeStories(ids); };
    return spec;
}

ListSpec sprintListSpec()
{
    ListSpec spec;
    spec.title = text("Sprints");
    spec.headers = {text("Nummer"), text("Stories"), text("Summe [SP]"), text("Sprintreview"),
                    text("Aufwand Review [Tage]")};
    spec.rows = [](const ProjectData &data) {
        QList<ListSpec::Row> rows;
        for (const Sprint &sprint : data.sprints) {
            int count = 0;
            int points = 0;
            for (const Story &story : data.stories) {
                if (story.sprintId == sprint.id) {
                    ++count;
                    points += story.effort;
                }
            }
            rows.append({sprint.id,
                         {TableCell(text("Sprint %1").arg(sprint.number), sprint.number),
                          TableCell::number(count), TableCell::number(points),
                          TableCell::date(sprint.reviewDate),
                          TableCell::number(sprint.reviewEffort)}});
        }
        return rows;
    };
    spec.edit = openDialog<SprintDialog>;
    spec.remove = [](ProjectData &data, const QStringList &ids) { data.removeSprints(ids); };
    spec.removeHint = text("Die eingeplanten Stories bleiben ohne Sprint erhalten.");
    return spec;
}

ListSpec releaseListSpec()
{
    ListSpec spec;
    spec.title = text("Production-Releases");
    spec.headers = {text("Datum"), text("Features")};
    spec.rows = [](const ProjectData &data) {
        QList<ListSpec::Row> rows;
        for (const Release &release : data.releases) {
            QStringList features;
            for (const QString &id : release.epicIds) {
                if (const Epic *epic = ProjectData::find(data.epics, id))
                    features << epic->name;
            }
            rows.append({release.id, {TableCell::date(release.date), features.join('\n')}});
        }
        return rows;
    };
    spec.edit = openDialog<ReleaseDialog>;
    spec.remove = [](ProjectData &data, const QStringList &ids) { data.removeReleases(ids); };
    spec.removeHint = text("Die Features bleiben erhalten.");
    return spec;
}

ListSpec storyStatusListSpec()
{
    ListSpec spec;
    spec.title = text("Story-Status (für alle Projekte)");
    spec.headers = {text("Position"), text("Name"), text("Beschreibung")};
    spec.nameColumn = 1;
    spec.rows = [](const ProjectData &data) {
        QList<ListSpec::Row> rows;
        for (const StoryStatus &status : data.storyStatuses)
            rows.append({status.id,
                         {TableCell::number(double(rows.size() + 1)), status.name,
                          shortText(status.description)}});
        return rows;
    };
    spec.edit = openDialog<StoryStatusDialog>;
    spec.remove = [](ProjectData &data, const QStringList &ids) { data.removeStoryStatuses(ids); };
    spec.removeHint =
        text("Die Liste gilt für alle Projekte. Stories dieses Projekts mit diesem Status erhalten "
             "den ersten verbleibenden Status, in anderen Projekten steht dort „(unbekannt)“. "
             "Mindestens ein Status bleibt immer bestehen.");
    return spec;
}

ListSpec skillListSpec()
{
    ListSpec spec;
    spec.title = text("Fachbereiche (für alle Projekte)");
    spec.headers = {text("Name"), text("Beschreibung")};
    spec.rows = [](const ProjectData &data) {
        QList<ListSpec::Row> rows;
        for (const Skill &skill : data.skills)
            rows.append({skill.id, {skill.name, shortText(skill.description)}});
        return rows;
    };
    spec.edit = openDialog<SkillDialog>;
    spec.remove = [](ProjectData &data, const QStringList &ids) { data.removeSkills(ids); };
    spec.removeHint = text("Die Liste gilt für alle Projekte.");
    return spec;
}
