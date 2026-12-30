// Automated tests of the data model and the dialogs.
// They only use temporary folders, never the real data of the user.
#include "DeveloperDialog.h"
#include "EpicDialog.h"
#include "ListSpecs.h"
#include "MainWindow.h"
#include "PeriodTable.h"
#include "SkillDialog.h"
#include "ReleaseDialog.h"
#include "SprintDialog.h"
#include "StoryDialog.h"
#include "StoryStatusDialog.h"

#include <QtTest>
#include <QtWidgets>

namespace {

void click(QWidget *dialog, const char *button)
{
    auto *b = dialog->findChild<QPushButton *>(button);
    QVERIFY2(b, button);
    QVERIFY2(b->isEnabled(), button);
    b->click();
}

void writeFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

ProjectData sampleData()
{
    ProjectData data;
    Developer dev;
    dev.id = "d1";
    dev.lastName = "Muster";
    dev.firstName = "Alex";
    dev.skillIds = {"k1", "foreign"};
    data.developers = {dev};
    data.skills = {Skill{"k1", "Backend", ""}};
    data.epics = {Epic{"e1", "Login", "", 5}};
    data.sprints = {Sprint{"s1", 1, QDate(2027, 1, 15), 1}};
    data.stories = {Story{"t1", "Maske", "Text", 3, "e1", "s1", "d1", "k1",
                          "In Progress"}};
    data.releases = {Release{"r1", QDate(2027, 3, 1), {"e1"}}};
    return data;
}

} // namespace

class TestPoApp : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(m_settings.isValid());
        QCoreApplication::setOrganizationName("PO_App_Test");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settings.path());
    }
    void init() { QSettings().clear(); }
    // A failed test must not leave handlers behind that refer to its variables.
    void cleanup() { qDeleteAll(findChildren<QTimer *>()); }

    void loadsVersion1File()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("old.json");
        writeFile(path, R"({"version":1,"developers":[{"id":"a","name":"Alt",
            "weeklyAbsence":{"monday":{"morning":true,"afternoon":true}},
            "workloads":[{"from":"2026-01-01","to":"2026-12-31","percent":80}]}]})");
        ProjectData data;
        QString error;
        QVERIFY2(data.load(path, &error), qPrintable(error));
        QCOMPARE(data.developers.size(), 1);
        QCOMPARE(data.developers[0].lastName, "Alt");
        QCOMPARE(data.developers[0].status, DeveloperStatus::Active);
        QCOMPARE(data.developers[0].workloadAt(QDate(2026, 12, 31)), 80);
        QVERIFY(data.save(path, &error));
        QVERIFY(!readFile(path).contains("developers"));
        QVERIFY(data.saveDevelopers(path, &error));
        QVERIFY(!readFile(path).contains("weeklyAbsence"));
    }

    void loadsVersion2File()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("old.json");
        writeFile(path, R"({"version":2,"developers":[],"stories":[
            {"id":"t","description":"Titel\nDetails","effort":2.5}],
            "release":{"date":"2027-03-01","epicIds":["e"]}})");
        ProjectData data;
        QString error;
        int version = 0;
        QVERIFY2(data.load(path, &error, &version), qPrintable(error));
        QCOMPARE(version, 2);
        QCOMPARE(data.stories[0].name, "Titel");
        QCOMPARE(data.stories[0].description, "Details");
        QCOMPARE(data.stories[0].effort, 3);
        QCOMPARE(data.stories[0].statusId, "Initial");
        QCOMPARE(data.releases.size(), 1);
        QVERIFY(!data.releases[0].id.isEmpty());
        QCOMPARE(data.releases[0].epicIds, QStringList("e"));
    }

    void roundTrip()
    {
        QTemporaryDir dir;
        const ProjectData data = sampleData();
        ProjectData loaded;
        QString error;
        QVERIFY(data.save(dir.filePath("p.json"), &error));
        QVERIFY(data.saveSkills(dir.filePath("k.json"), &error));
        QVERIFY(loaded.load(dir.filePath("p.json"), &error));
        QVERIFY(loaded.loadSkills(dir.filePath("k.json"), &error));
        QVERIFY(!loaded.sameAs(data)); // developers are not part of the project
        QVERIFY(data.saveDevelopers(dir.filePath("d.json"), &error));
        QVERIFY(loaded.loadDevelopers(dir.filePath("d.json"), &error));
        QVERIFY(loaded.sameAs(data));
        // The shared lists are not projects.
        QVERIFY(!loaded.load(dir.filePath("k.json"), &error));
        QVERIFY(!loaded.load(dir.filePath("d.json"), &error));
        QVERIFY(loaded.sameAs(data));
    }

    void removingClearsReferences()
    {
        ProjectData data = sampleData();
        data.removeEpics({"e1"});
        data.removeSprints({"s1"});
        data.removeSkills({"k1"});
        QCOMPARE(data.stories.size(), 1);
        const Story &s = data.stories[0];
        QVERIFY(s.epicId.isEmpty() && s.sprintId.isEmpty() && s.skillId.isEmpty());
        QVERIFY(data.releases[0].epicIds.isEmpty());
    }

    void applyCancelEnter()
    {
        ProjectData data;
        SkillDialog dialog(data, QString());
        QSignalSpy applied(&dialog, &EditDialog::applied);
        dialog.show();
        auto *name = dialog.findChild<QLineEdit *>();
        name->setText("Eins");
        click(&dialog, "apply");
        QVERIFY(dialog.isVisible());
        QCOMPARE(data.skills.size(), 1);
        name->setText("Zwei");
        click(&dialog, "cancel");
        QVERIFY(!dialog.isVisible());
        QCOMPARE(data.skills[0].name, "Eins");
        QCOMPARE(applied.count(), 1);

        SkillDialog again(data, data.skills[0].id);
        again.show();
        again.findChild<QLineEdit *>()->setText("Drei");
        click(&again, "enter");
        QVERIFY(!again.isVisible());
        QCOMPARE(data.skills.size(), 1);
        QCOMPARE(data.skills[0].name, "Drei");
    }

    void storyFromEpicDialog_data()
    {
        // A saved story survives, no matter how the epic dialog is closed.
        QTest::addColumn<QString>("button");
        QTest::newRow("enter") << "enter";
        QTest::newRow("cancel") << "cancel";
    }
    void storyFromEpicDialog()
    {
        QFETCH(QString, button);
        ProjectData data;
        EpicDialog dialog(data, QString());
        dialog.show();
        dialog.findChild<QLineEdit *>("name")->setText("Export");
        dialog.findChild<QDoubleSpinBox *>()->setValue(5);
        onModal([](QWidget *story) {
            QVERIFY(!story->findChild<QComboBox *>("epic")->isEnabled());
            story->findChild<QLineEdit *>("name")->setText("CSV");
            story->findChild<QSpinBox *>()->setValue(2);
            story->findChild<QComboBox *>("status")->setCurrentText("Tested");
            click(story, "enter");
        });
        click(&dialog, "newStory");
        QCOMPARE(dialog.findChild<QTableWidget *>()->rowCount(), 1);
        QCOMPARE(dialog.findChild<QLabel *>("total")->text(), "2 SP");
        QCOMPARE(dialog.findChild<QLabel *>("rest")->text(), "3 SP");
        click(&dialog, qPrintable(button));
        QCOMPARE(data.stories.size(), 1);
        QCOMPARE(data.epics.size(), 1);
        QCOMPARE(data.stories[0].epicId, data.epics[0].id);
        QCOMPARE(data.stories[0].statusId, "Tested");
        QCOMPARE(data.epics[0].name, "Export");
    }

    void developerDialog()
    {
        ProjectData data = sampleData();
        DeveloperDialog dialog(data, "d1");
        dialog.show();
        auto *tabs = dialog.findChild<QTabWidget *>();
        for (int i = 0; i < tabs->count(); ++i)
            QVERIFY(!tabs->tabText(i).contains("Wochentag"));
        dialog.findChild<QLineEdit *>("firstName")->setText("Kim");
        click(&dialog, "enter");
        QCOMPARE(data.developers[0].firstName, "Kim");
        // Skills that are unknown on this PC must survive.
        QCOMPARE(data.developers[0].skillIds, QStringList({"k1", "foreign"}));
    }

    void sprintAssignsStories()
    {
        ProjectData data = sampleData();
        SprintDialog dialog(data, QString());
        dialog.show();
        auto *list = dialog.findChild<QListWidget *>();
        QCOMPARE(list->item(0)->checkState(), Qt::Unchecked);
        list->item(0)->setCheckState(Qt::Checked);
        click(&dialog, "enter");
        QCOMPARE(data.sprints.size(), 2);
        QCOMPARE(data.sprints[1].number, 2);
        QCOMPARE(data.sprints[1].reviewDate, QDate(2027, 1, 29));
        QCOMPARE(data.stories[0].sprintId, data.sprints[1].id);
    }

    void storiesInSprintDialog()
    {
        ProjectData data = sampleData();
        data.stories.append(Story{"t2", "Zweite", "", 1, "", "", "", ""});
        SprintDialog dialog(data, "s1");
        dialog.show();
        auto *list = dialog.findChild<QListWidget *>();
        list->item(1)->setCheckState(Qt::Checked); // not applied yet

        onModal([](QWidget *story) {
            QVERIFY(!story->findChild<QComboBox *>("sprint")->isEnabled());
            story->findChild<QLineEdit *>("name")->setText("Dritte");
            click(story, "enter");
        });
        click(&dialog, "newStory");
        QCOMPARE(list->count(), 3);
        QCOMPARE(data.stories[2].sprintId, "s1");
        QCOMPARE(list->item(2)->checkState(), Qt::Checked);
        QCOMPARE(list->item(1)->checkState(), Qt::Checked); // still pending
        QVERIFY(data.stories[1].sprintId.isEmpty());

        // Double-click opens the story; moving it out of the sprint unchecks it.
        onModal([](QWidget *story) {
            QCOMPARE(story->findChild<QLineEdit *>("name")->text(), "Maske");
            story->findChild<QComboBox *>("sprint")->setCurrentIndex(0);
            click(story, "enter");
        });
        emit list->itemDoubleClicked(list->item(0));
        QCOMPARE(list->item(0)->checkState(), Qt::Unchecked);
        click(&dialog, "enter");
        QVERIFY(data.stories[0].sprintId.isEmpty());
        QCOMPARE(data.stories[1].sprintId, "s1");
    }

    void releaseCreatesFeaturesAndSprints()
    {
        ProjectData data = sampleData();
        ReleaseDialog dialog(data, QString());
        dialog.show();
        onModal([](QWidget *epic) {
            epic->findChild<QLineEdit *>("name")->setText("Export");
            click(epic, "enter");
        });
        click(&dialog, "newEpic");
        onModal([](QWidget *sprint) { click(sprint, "enter"); });
        click(&dialog, "newSprint");
        QCOMPARE(dialog.findChild<QListWidget *>("sprints")->count(), 2);
        click(&dialog, "enter");
        QCOMPARE(data.epics.size(), 2);
        QCOMPARE(data.sprints.size(), 2);
        QCOMPARE(data.releases.size(), 2);
        // The new feature belongs to the new release only. (Sorted by date.)
        const Release &created = data.releases[data.releases[0].id == "r1" ? 1 : 0];
        QCOMPARE(created.epicIds, QStringList(data.epics[1].id));
    }

    void developerList()
    {
        ProjectData data = sampleData();
        data.developers.append(data.developers[0]);
        data.developers[1].id = "d2";
        ListDialog list(data, developerListSpec(DeveloperStatus::Active));
        list.show();
        auto *table = list.findChild<QTableWidget *>();
        auto *update = list.findChild<QPushButton *>("update");
        auto *deactivate = list.findChild<QPushButton *>("deactivate");
        QCOMPARE(table->rowCount(), 2);
        QVERIFY(!update->isEnabled() && !deactivate->isEnabled());
        table->item(0, 0)->setCheckState(Qt::Checked);
        QVERIFY(update->isEnabled() && deactivate->isEnabled());
        table->item(1, 0)->setCheckState(Qt::Checked);
        QVERIFY(!update->isEnabled() && deactivate->isEnabled());
        click(&list, "deactivate");
        QCOMPARE(table->rowCount(), 0);
        QCOMPARE(data.developerCount(DeveloperStatus::Active), 2); // not applied yet
        click(&list, "enter");
        QCOMPARE(data.developerCount(DeveloperStatus::Inactive), 2);
    }

    void developerStatus_data()
    {
        QTest::addColumn<DeveloperStatus>("from");
        QTest::addColumn<QString>("button");
        QTest::addColumn<DeveloperStatus>("to");
        using S = DeveloperStatus;
        QTest::newRow("active > inactive") << S::Active << "deactivate" << S::Inactive;
        QTest::newRow("active > retired") << S::Active << "retire" << S::Retired;
        QTest::newRow("inactive > active") << S::Inactive << "activate" << S::Active;
        QTest::newRow("inactive > retired") << S::Inactive << "retire" << S::Retired;
        QTest::newRow("retired > active") << S::Retired << "activate" << S::Active;
        QTest::newRow("retired > inactive") << S::Retired << "deactivate" << S::Inactive;
    }
    void developerStatus()
    {
        QFETCH(DeveloperStatus, from);
        QFETCH(QString, button);
        QFETCH(DeveloperStatus, to);
        ProjectData data = sampleData();
        data.developers[0].status = from;
        ListDialog list(data, developerListSpec(from));
        list.show();
        QVERIFY(!list.findChild<QPushButton *>("remove")); // never deleted
        list.findChild<QTableWidget *>()->item(0, 0)->setCheckState(Qt::Checked);
        click(&list, qPrintable(button));
        click(&list, "enter");
        QCOMPARE(data.developers[0].status, to);
        QCOMPARE(data.stories[0].developerId, "d1");
        const Developer loaded = Developer::fromJson(data.developers[0].toJson());
        QCOMPARE(loaded.status, to);
    }

    void olderDeveloperFlag()
    {
        QCOMPARE(Developer::fromJson({{"active", false}}).status, DeveloperStatus::Inactive);
        QCOMPARE(Developer::fromJson({{"active", true}}).status, DeveloperStatus::Active);
    }

    void storyStatusList()
    {
        const QStringList expected{"Initial", "Rejected", "Ready",
                                   "In Progress", "Tested", "Approved"};
        ProjectData data;
        StoryDialog dialog(data, QString());
        const auto *combo = dialog.findChild<QComboBox *>("status");
        QStringList shown;
        for (int i = 0; i < combo->count(); ++i)
            shown << combo->itemText(i);
        QCOMPARE(shown, expected);
        // Files written before the list could be edited contain the names.
        for (const QString &name : expected) {
            const Story story = Story::fromJson({{"status", name}});
            QCOMPARE(ProjectData::find(data.storyStatuses, story.statusId)->name, name);
        }
    }

    void editStoryStatuses()
    {
        ProjectData data = sampleData();
        // New status at position 5, i.e. after "In Progress".
        StoryStatusDialog create(data, QString());
        create.show();
        QCOMPARE(create.findChild<QSpinBox *>()->value(), 7); // default: at the end
        create.findChild<QLineEdit *>()->setText("Review");
        create.findChild<QSpinBox *>()->setValue(5);
        click(&create, "enter");
        QCOMPARE(data.storyStatuses.size(), 7);
        QCOMPARE(data.storyStatuses[4].name, "Review");

        // Renaming and moving keeps the status of the stories.
        StoryStatusDialog rename(data, "In Progress");
        rename.show();
        QCOMPARE(rename.findChild<QSpinBox *>()->value(), 4);
        rename.findChild<QLineEdit *>()->setText("In Arbeit");
        rename.findChild<QSpinBox *>()->setValue(1);
        click(&rename, "enter");
        QCOMPARE(data.storyStatuses.size(), 7);
        QCOMPARE(data.storyStatuses[0].name, "In Arbeit");
        QCOMPARE(StoryDialog(data, "t1").findChild<QComboBox *>("status")->currentText(),
                 "In Arbeit");
        QCOMPARE(StoryDialog(data, QString()).findChild<QComboBox *>("status")->currentIndex(), 0);

        // A name must be unique.
        StoryStatusDialog duplicate(data, "Tested");
        duplicate.show();
        duplicate.findChild<QLineEdit *>()->setText("review");
        onModal([](QWidget *box) { box->close(); });
        click(&duplicate, "enter");
        QVERIFY(duplicate.isVisible());
        QCOMPARE(ProjectData::find(data.storyStatuses, "Tested")->name, "Tested");
    }

    void removeStoryStatuses()
    {
        ProjectData data = sampleData();
        data.removeStoryStatuses({"Initial", "In Progress"});
        QCOMPARE(data.storyStatuses.size(), 4);
        QCOMPARE(data.stories[0].statusId, "Rejected");
        QStringList all;
        for (const StoryStatus &status : data.storyStatuses)
            all << status.id;
        data.removeStoryStatuses(all);
        QCOMPARE(data.storyStatuses.size(), 1);
        QCOMPARE(data.stories[0].statusId, "Rejected");

        // Status that was removed while another project was open.
        data.stories[0].statusId = "gone";
        StoryDialog dialog(data, "t1");
        dialog.show();
        QCOMPARE(dialog.findChild<QComboBox *>("status")->currentText(), "(unbekannt)");
        click(&dialog, "enter");
        QCOMPARE(data.stories[0].statusId, "gone");
    }

    void storyStatusesSurviveRestart()
    {
        QTemporaryDir dir;
        {
            MainWindow window(dir.path());
            window.show();
            QVERIFY(!QFile::exists(dir.filePath("story_status.json")));
            onModal([this](QWidget *list) {
                onModal([](QWidget *status) {
                    status->findChild<QLineEdit *>()->setText("Review");
                    click(status, "enter");
                });
                click(list, "new");
                click(list, "cancel");
            });
            trigger(window, "Story-Status...");
            QVERIFY(!window.windowTitle().contains('*'));
        }
        MainWindow restarted(dir.path());
        restarted.show();
        int index = -1;
        onModal([&](QWidget *story) {
            index = story->findChild<QComboBox *>("status")->findText("Review");
            click(story, "cancel");
        });
        for (const QMenu *menu : restarted.findChildren<QMenu *>()) {
            if (menu->title() == "Story")
                menu->actions().first()->trigger();
        }
        QCOMPARE(index, 6);

        // An empty list is refused, the default list stays.
        writeFile(dir.filePath("empty.json"), R"({"storyStatuses":[]})");
        ProjectData data;
        QString error;
        QVERIFY(!data.loadStoryStatuses(dir.filePath("empty.json"), &error));
        QCOMPARE(data.storyStatuses.size(), 6);
    }

    void storyOffersDevelopersWithSkill()
    {
        ProjectData data = sampleData(); // d1 has the skill k1, which t1 needs
        data.skills.append(Skill{"k2", "Datenbank", ""});
        Developer other;
        other.id = "d2";
        other.lastName = "Beispiel";
        other.firstName = "Kim";
        other.skillIds = {"k2"};
        data.developers.append(other);

        StoryDialog dialog(data, "t1");
        dialog.show();
        auto *skill = dialog.findChild<QComboBox *>("skill");
        auto *developer = dialog.findChild<QComboBox *>("developer");
        const auto offered = [developer] {
            QStringList ids;
            for (int i = 1; i < developer->count(); ++i)
                ids << developer->itemData(i).toString();
            return ids;
        };
        QCOMPARE(offered(), QStringList("d1"));
        QCOMPARE(developer->currentData().toString(), "d1");
        skill->setCurrentIndex(skill->findData("k2"));
        QCOMPARE(offered(), QStringList("d2"));
        QCOMPARE(developer->currentData().toString(), QString()); // d1 does not fit
        skill->setCurrentIndex(skill->findData("k1"));
        QCOMPARE(developer->currentData().toString(), "d1"); // fits again
        skill->setCurrentIndex(0); // any skill
        QCOMPARE(offered(), QStringList({"d1", "d2"}));
        skill->setCurrentIndex(skill->findData("k2"));
        developer->setCurrentIndex(1);
        click(&dialog, "enter");
        QCOMPARE(data.stories[0].developerId, "d2");
        QCOMPARE(data.stories[0].skillId, "k2");

        // A saved developer without the skill stays, but is marked.
        data.stories[0].developerId = "d1";
        StoryDialog mismatch(data, "t1");
        mismatch.show();
        QCOMPARE(mismatch.findChild<QComboBox *>("developer")->currentText(),
                 "Muster, Alex (Fachbereich fehlt)");
        click(&mismatch, "enter");
        QCOMPARE(data.stories[0].developerId, "d1");
    }

    void retiredDeveloperInStory()
    {
        ProjectData data = sampleData();
        data.developers[0].status = DeveloperStatus::Retired;
        StoryDialog fresh(data, QString());
        QCOMPARE(fresh.findChild<QComboBox *>("developer")->findData("d1"), -1);
        // An existing story keeps its developer when it is edited.
        StoryDialog existing(data, "t1");
        existing.show();
        QCOMPARE(existing.findChild<QComboBox *>("developer")->currentText(),
                 "Muster, Alex (ausgeschieden)");
        click(&existing, "enter");
        QCOMPARE(data.stories[0].developerId, "d1");
    }

    void developerColumns()
    {
        ProjectData data = sampleData();
        Developer &dev = data.developers[0];
        data.skills.append(Skill{"k2", "Datenbank", ""});
        dev.skillIds = {"k1", "k2"};
        dev.vacations = {{QDate(2027, 2, 1), QDate(2027, 2, 12)},
                         {QDate(2027, 5, 7), QDate(2027, 5, 7)}};
        dev.otherProjects = {{{QDate(2027, 3, 1), QDate(2027, 3, 5)}, "Umzug"}};
        ListDialog list(data, developerListSpec(DeveloperStatus::Active));
        const auto *table = list.findChild<QTableWidget *>();
        QStringList headers;
        QStringList cells;
        for (int c = 0; c < table->columnCount(); ++c) {
            headers << table->horizontalHeaderItem(c)->text();
            cells << table->item(0, c)->text();
        }
        QCOMPARE(headers, QStringList({"Vorname", "Fachbereiche", "Pensum heute",
                                       "Andere Projekte", "Ferien"}));
        QCOMPARE(cells, QStringList({"Alex", "Backend\nDatenbank", "-",
                                     "Umzug (01.03.2027 - 05.03.2027)",
                                     "01.02.2027 - 12.02.2027\n07.05.2027"}));
    }

    void storyListSorting()
    {
        ProjectData data = sampleData();
        data.sprints = {Sprint{"s2", 2, {}, 1}, Sprint{"s10", 10, {}, 1}};
        data.stories = {
            Story{"a", "A", "", 10, "", "s10", "", "", "Ready"},
            Story{"b", "B", "", 9, "e1", "s2", "d1", "k1", "Rejected"},
            Story{"c", "C", "", 100, "", "", "", "", "Initial"}};
        ListDialog list(data, storyListSpec());
        list.show();
        auto *table = list.findChild<QTableWidget *>();
        const auto names = [table] {
            QString result;
            for (int r = 0; r < table->rowCount(); ++r)
                result += table->item(r, 2)->text();
            return result;
        };
        const auto clickHeader = [table](int column) {
            QHeaderView *header = table->horizontalHeader();
            QTest::mouseClick(header->viewport(), Qt::LeftButton, {},
                              QPoint(header->sectionViewportPosition(column) + 15,
                                     header->height() / 2));
        };
        QCOMPARE(names(), "CBA"); // by sprint as numbers, unassigned first
        clickHeader(4);
        QCOMPARE(names(), "BAC"); // by effort as numbers
        clickHeader(4);
        QCOMPARE(names(), "CAB");
        clickHeader(3);
        QCOMPARE(names(), "CBA"); // by status in its logical order

        // The check mark moves along with its row; the story is found by its id.
        table->item(0, 0)->setCheckState(Qt::Checked);
        clickHeader(2);
        QCOMPARE(names(), "ABC");
        QCOMPARE(table->item(2, 0)->checkState(), Qt::Checked);
        QString question;
        onModal([&](QWidget *box) {
            question = qobject_cast<QMessageBox *>(box)->text();
            qobject_cast<QMessageBox *>(box)->button(QMessageBox::Yes)->click();
        });
        click(&list, "remove");
        QVERIFY(question.contains("- C"));
        click(&list, "enter");
        QCOMPARE(data.stories.size(), 2);
        QCOMPARE(data.stories[1].id, "b");
    }

    void periodSorting()
    {
        PeriodTable periods(PeriodTable::ExtraColumn::Percent, "Pensum", false, "Neu");
        periods.setRows({{QDate(2027, 1, 1), QDate(2027, 1, 31), 80, {}},
                         {QDate(2027, 2, 1), QDate(2027, 2, 28), 50, {}}});
        auto *table = periods.findChild<QTableWidget *>();
        table->horizontalHeader()->setSortIndicator(2, Qt::AscendingOrder);
        QCOMPARE(qobject_cast<QSpinBox *>(table->cellWidget(0, 2))->value(), 50);
        QCOMPARE(qobject_cast<QDateEdit *>(table->cellWidget(0, 0))->date(), QDate(2027, 2, 1));
        QCOMPARE(periods.rows().first().percent, 80); // still returned by date
    }

    void menuShortcuts_data()
    {
        QTest::addColumn<QList<int>>("keys"); // the first one with Alt
        QTest::addColumn<bool>("holdAlt");
        QTest::addColumn<QString>("title");
        const auto chord = [](const char *name, int a, int b, const QString &title) {
            QTest::addRow("%s", name) << QList<int>{a, b} << false << title;
            QTest::addRow("%s, Alt held", name) << QList<int>{a, b} << true << title;
        };
        const auto single = [](const char *name, int key, const QString &title) {
            QTest::addRow("%s", name) << QList<int>{key} << false << title;
        };
        chord("active", Qt::Key_E, Qt::Key_A, "Aktive Entwickler");
        chord("inactive", Qt::Key_E, Qt::Key_I, "Inaktive Entwickler");
        chord("epic create", Qt::Key_F, Qt::Key_C, "Epic/Feature erstellen");
        chord("epic update", Qt::Key_F, Qt::Key_U, "Epics / Features");
        chord("sprint create", Qt::Key_S, Qt::Key_C, "Sprint erstellen");
        chord("sprint update", Qt::Key_S, Qt::Key_U, "Sprints");
        single("story create", Qt::Key_1, "Story erstellen");
        single("story update", Qt::Key_2, "Stories");
        single("skills", Qt::Key_B, "Fachbereiche (für alle Projekte)");
        single("story status", Qt::Key_3, "Story-Status (für alle Projekte)");
    }
    void menuShortcuts()
    {
        QFETCH(QList<int>, keys);
        QFETCH(bool, holdAlt);
        QFETCH(QString, title);
        QTemporaryDir dir;
        MainWindow window(dir.path());
        QVERIFY(showActive(window));
        QString opened;
        onModal([&](QWidget *dialog) {
            opened = dialog->windowTitle();
            for (const char *button : {"apply", "cancel", "enter"})
                QVERIFY(dialog->findChild<QPushButton *>(button));
            click(dialog, "cancel");
        });
        QTest::keyClick(&window, Qt::Key(keys[0]), Qt::AltModifier);
        if (keys.size() > 1)
            QTest::keyClick(&window, Qt::Key(keys[1]),
                            holdAlt ? Qt::AltModifier : Qt::NoModifier);
        QTRY_COMPARE(opened, title);
    }

    void shortcutsAreUniqueAndComplete()
    {
        QTemporaryDir dir;
        MainWindow window(dir.path());
        QSet<QString> seen;
        QStringList without;
        for (const QMenu *menu : window.findChildren<QMenu *>()) {
            for (const QAction *action : menu->actions()) {
                if (action->isSeparator() || action->menu())
                    continue;
                if (action->shortcuts().isEmpty())
                    without << menu->title() + "/" + action->text();
                for (const QKeySequence &key : action->shortcuts()) {
                    QVERIFY2(!seen.contains(key.toString()), qPrintable(key.toString()));
                    seen << key.toString();
                }
            }
        }
        without.sort();
        QCOMPARE(without, QStringList({"&Datei/Neues Projekt erstellen...",
                                       "Entwickler/Ausgeschieden...",
                                       "Production-Release/Erstellen...",
                                       "Production-Release/Update..."}));
    }

    // Findings of 2026-12-19: developers and skills were lost when an outer
    // dialog was cancelled, so they were missing after a restart.
    void nestedEntriesSurviveRestart()
    {
        QTemporaryDir dir;
        {
            MainWindow window(dir.path());
            window.show();
            onModal([this](QWidget *list) {
                onModal([this](QWidget *developer) {
                    developer->findChild<QLineEdit *>("lastName")->setText("Muster");
                    developer->findChild<QLineEdit *>("firstName")->setText("Alex");
                    onModal([this](QWidget *skills) {
                        onModal([](QWidget *skill) {
                            skill->findChild<QLineEdit *>()->setText("Backend");
                            click(skill, "enter");
                        });
                        click(skills, "new");
                        click(skills, "cancel");
                    });
                    click(developer, "manageSkills");
                    click(developer, "enter");
                });
                click(list, "new");
                click(list, "cancel");
            });
            trigger(window, "Aktive...");
            QVERIFY(!window.windowTitle().contains('*'));
        }
        MainWindow restarted(dir.path());
        QVERIFY(showActive(restarted));
        int developers = 0;
        int skills = 0;
        onModal([&](QWidget *story) {
            developers = story->findChild<QComboBox *>("developer")->findText("Muster, Alex");
            skills = story->findChild<QComboBox *>("skill")->findText("Backend");
            click(story, "cancel");
        });
        QTest::keyClick(&restarted, Qt::Key_1, Qt::AltModifier);
        QTRY_COMPARE(developers, 1);
        QCOMPARE(skills, 1);
        onModal([](QWidget *list) {
            QCOMPARE(list->findChild<QTableWidget *>()->rowCount(), 1);
            click(list, "cancel");
        });
        trigger(restarted, "Fachbereiche...");
    }

    // Up to version 3 the developers were part of the project.
    void developersMoveToSharedList()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("po_app_data.json");
        const QByteArray old = R"({"version":3,
            "developers":[{"id":"a","lastName":"Muster","firstName":"Alex"},
                          {"id":"b","lastName":"Beispiel","firstName":"Kim"}],
            "epics":[{"id":"e","description":"Export\nals CSV","estimate":3}],
            "stories":[{"id":"t","name":"T","effort":1,"developerId":"a"}]})";
        writeFile(path, old);
        // Alex was already entered in another project.
        writeFile(dir.filePath("entwickler.json"), R"({"version":1,
            "developerList":[{"id":"x","lastName":"Muster","firstName":"Alex"}]})");
        for (int start = 0; start < 2; ++start) {
            MainWindow window(dir.path());
            QVERIFY(!window.windowTitle().contains('*'));
            ProjectData data;
            QString error;
            QVERIFY(data.loadDevelopers(dir.filePath("entwickler.json"), &error));
            QCOMPARE(data.developers.size(), 2);
            QCOMPARE(data.developers[0].id, "b");
            QCOMPARE(data.developers[1].id, "x");
            int version = 0;
            QVERIFY(data.load(path, &error, &version));
            QCOMPARE(version, 4);
            QCOMPARE(data.stories[0].developerId, "x");
            QCOMPARE(data.epics[0].name, "Export");
            QCOMPARE(data.epics[0].description, "als CSV");
            QCOMPARE(readFile(path + ".v3.bak"), old);
        }
    }

    void skillsAreSavedIndependently()
    {
        QTemporaryDir dir;
        MainWindow window(dir.path());
        window.show();
        onModal([this](QWidget *list) {
            onModal([](QWidget *skill) {
                skill->findChild<QLineEdit *>()->setText("Datenbank");
                click(skill, "enter");
            });
            click(list, "new");
            click(list, "enter");
        });
        trigger(window, "Fachbereiche...");
        QVERIFY(readFile(dir.filePath("fachbereiche.json")).contains("Datenbank"));
        QVERIFY(!window.windowTitle().contains('*'));
    }

    void damagedProjectIsNotOverwritten()
    {
        QTemporaryDir dir;
        writeFile(dir.filePath("po_app_data.json"), "{broken");
        onModal([](QWidget *box) { box->close(); });
        MainWindow window(dir.path());
        QVERIFY(window.windowTitle().startsWith("(ohne Datei)"));
        QCOMPARE(readFile(dir.filePath("po_app_data.json")), "{broken");
    }

private:
    // Shortcuts only work in the active window.
    static bool showActive(MainWindow &window)
    {
        window.show();
        window.activateWindow();
        return QTest::qWaitForWindowActive(&window);
    }

    void trigger(const MainWindow &window, const QString &text)
    {
        for (QAction *action : window.findChildren<QAction *>()) {
            if (action->text() == text) {
                action->trigger();
                return;
            }
        }
        QFAIL(qPrintable(text));
    }

    // Calls the handler as soon as a new modal dialog is open.
    void onModal(const std::function<void(QWidget *)> &handler)
    {
        auto *timer = new QTimer(this);
        QWidget *before = QApplication::activeModalWidget();
        connect(timer, &QTimer::timeout, this, [=] {
            QWidget *dialog = QApplication::activeModalWidget();
            if (!dialog || dialog == before)
                return;
            timer->stop();
            timer->deleteLater();
            const QPointer<QWidget> guard(dialog);
            handler(dialog);
            // Do not block the test if a check in the handler failed.
            if (QTest::currentTestFailed() && guard && guard->isVisible())
                guard->close();
        });
        timer->start(10);
    }

    QTemporaryDir m_settings;
};

QTEST_MAIN(TestPoApp)
#include "tst_po_app.moc"
