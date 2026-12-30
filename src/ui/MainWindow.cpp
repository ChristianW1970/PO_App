#include "MainWindow.h"

#include "EpicDialog.h"
#include "ListSpecs.h"
#include "ReleaseDialog.h"
#include "SprintDialog.h"
#include "StoryDialog.h"

#include <QAction>
#include <QCloseEvent>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QStatusBar>

#include <algorithm>

namespace {

const char *const kLastFileKey = "lastFile";

// Two-step shortcut "Alt + first + second". Works whether Alt is released
// before the second key or held down.
QList<QKeySequence> altChord(const QString &first, const QString &second)
{
    return {QKeySequence(QString("Alt+%1, %2").arg(first, second)),
            QKeySequence(QString("Alt+%1, Alt+%2").arg(first, second))};
}

} // namespace

MainWindow::MainWindow(const QString &dataDir, QWidget *parent)
    : QMainWindow(parent), m_dataDir(dataDir),
      m_shared{{"fachbereiche.json", tr("Die Fachbereiche"), &ProjectData::loadSkills,
                &ProjectData::saveSkills, &ProjectData::skillsToJson},
               {"story_status.json", tr("Die Story-Status"), &ProjectData::loadStoryStatuses,
                &ProjectData::saveStoryStatuses, &ProjectData::storyStatusesToJson},
               {"entwickler.json", tr("Die Entwickler"), &ProjectData::loadDevelopers,
                &ProjectData::saveDevelopers, &ProjectData::developersToJson}}
{
    // Developers are not shown here; they are managed via the menu.
    auto *placeholder = new QLabel(tr("PO_App"), this);
    placeholder->setAlignment(Qt::AlignCenter);
    placeholder->setStyleSheet("color: gray; font-size: 24pt;");
    setCentralWidget(placeholder);

    createMenus();
    m_savedProject = m_data.projectToJson();
    loadShared();

    // Reopen the last used file, otherwise use the default location.
    const QString lastFile = QSettings().value(kLastFileKey).toString();
    const QString path =
        QFileInfo::exists(lastFile) ? lastFile : m_dataDir + "/po_app_data.json";
    // If an existing file cannot be read, m_path stays empty so that saving
    // asks for a name instead of overwriting that file.
    if (QFileInfo::exists(path))
        loadFrom(path);
    else
        m_path = path;

    updateDisplay();
    resize(900, 500);
}

void MainWindow::addItem(QMenu *menu, const QString &text, const QList<QKeySequence> &shortcuts,
                         const std::function<void()> &handler)
{
    QAction *action = menu->addAction(text);
    action->setShortcuts(shortcuts);
    connect(action, &QAction::triggered, this, handler);
}

void MainWindow::createMenus()
{
    QMenu *file = menuBar()->addMenu(tr("&Datei"));
    addItem(file, tr("Neues Projekt erstellen..."), {}, [this] { newProject(); });
    addItem(file, tr("Projekt öffnen..."), {QKeySequence("Alt+O")}, [this] { openProject(); });
    file->addSeparator();
    addItem(file, tr("Projekt speichern"), {QKeySequence("Ctrl+S")}, [this] { save(); });
    addItem(file, tr("Projekt speichern unter..."), {QKeySequence("Ctrl+Alt+S")},
            [this] { saveAs(); });
    file->addSeparator();
    addItem(file, tr("Programm beenden"), {QKeySequence("Alt+F4")}, [this] { close(); });

    QMenu *data = menuBar()->addMenu(tr("Da&ta"));
    QMenu *developers = data->addMenu(tr("Entwickler"));
    addItem(developers, tr("Aktive..."), altChord("E", "A"),
            [this] { run(ListDialog(m_data, developerListSpec(DeveloperStatus::Active), this)); });
    addItem(developers, tr("Inaktive..."), altChord("E", "I"),
            [this] { run(ListDialog(m_data, developerListSpec(DeveloperStatus::Inactive), this)); });
    addItem(developers, tr("Ausgeschieden..."), {},
            [this] { run(ListDialog(m_data, developerListSpec(DeveloperStatus::Retired), this)); });

    QMenu *epics = data->addMenu(tr("Epic/Features"));
    addItem(epics, tr("Erstellen..."), altChord("F", "C"),
            [this] { run(EpicDialog(m_data, QString(), this)); });
    addItem(epics, tr("Update..."), altChord("F", "U"),
            [this] { run(ListDialog(m_data, epicListSpec(), this)); });

    QMenu *sprints = data->addMenu(tr("Sprint"));
    addItem(sprints, tr("Erstellen..."), altChord("S", "C"),
            [this] { run(SprintDialog(m_data, QString(), this)); });
    addItem(sprints, tr("Update..."), altChord("S", "U"),
            [this] { run(ListDialog(m_data, sprintListSpec(), this)); });

    QMenu *stories = data->addMenu(tr("Story"));
    addItem(stories, tr("Erstellen..."), {QKeySequence("Alt+1")},
            [this] { run(StoryDialog(m_data, QString(), this)); });
    addItem(stories, tr("Update..."), {QKeySequence("Alt+2")},
            [this] { run(ListDialog(m_data, storyListSpec(), this)); });

    QMenu *releases = data->addMenu(tr("Production-Release"));
    addItem(releases, tr("Erstellen..."), {},
            [this] { run(ReleaseDialog(m_data, QString(), this)); });
    addItem(releases, tr("Update..."), {},
            [this] { run(ListDialog(m_data, releaseListSpec(), this)); });

    data->addSeparator();
    addItem(data, tr("Fachbereiche..."), {QKeySequence("Alt+B")},
            [this] { run(ListDialog(m_data, skillListSpec(), this)); });
    addItem(data, tr("Story-Status..."), {QKeySequence("Alt+3")},
            [this] { run(ListDialog(m_data, storyStatusListSpec(), this)); });
}

void MainWindow::run(EditDialog &&dialog)
{
    connect(&dialog, &EditDialog::applied, this, &MainWindow::dataChanged);
    dialog.exec();
}

void MainWindow::dataChanged()
{
    // Apply and Enter save to disk right away, so nothing is lost on a restart.
    saveShared();
    // Without a usable file the user is asked for one when saving or closing.
    if (m_data.projectToJson() != m_savedProject && !m_path.isEmpty())
        saveTo(m_data, m_path);
    updateDisplay();
}

bool MainWindow::isDirty() const
{
    return m_data.projectToJson() != m_savedProject
           || std::any_of(m_shared.begin(), m_shared.end(), [this](const SharedList &list) {
                  return (m_data.*list.toJson)() != list.saved;
              });
}

void MainWindow::updateDisplay()
{
    const QString name = m_path.isEmpty() ? tr("(ohne Datei)") : QDir::toNativeSeparators(m_path);
    setWindowTitle(QString("%1%2 - PO_App").arg(name, isDirty() ? " *" : ""));

    // Releases are sorted by date: show the next one.
    QDate nextRelease;
    for (const Release &release : std::as_const(m_data.releases)) {
        if (release.date >= QDate::currentDate()) {
            nextRelease = release.date;
            break;
        }
    }
    statusBar()->showMessage(
        tr("Entwickler: %1 aktiv, %2 inaktiv, %3 ausgeschieden | Epics: %4 | Stories: %5 | "
           "Sprints: %6 | Nächster PR: %7")
            .arg(m_data.developerCount(DeveloperStatus::Active))
            .arg(m_data.developerCount(DeveloperStatus::Inactive))
            .arg(m_data.developerCount(DeveloperStatus::Retired))
            .arg(m_data.epics.size())
            .arg(m_data.stories.size())
            .arg(m_data.sprints.size())
            .arg(nextRelease.isValid() ? nextRelease.toString("dd.MM.yyyy") : "-"));
}

bool MainWindow::maybeSave()
{
    if (!isDirty())
        return true;
    const auto answer = QMessageBox::question(
        this, tr("Ungespeicherte Änderungen"),
        tr("Es gibt ungespeicherte Änderungen. Jetzt speichern?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    if (answer == QMessageBox::Save)
        return save();
    return answer == QMessageBox::Discard;
}

bool MainWindow::loadFrom(const QString &path)
{
    QString error;
    int version = 0;
    if (!m_data.load(path, &error, &version)) {
        QMessageBox::warning(this, tr("Fehler beim Laden"),
                             tr("Datei %1 konnte nicht geladen werden:\n%2")
                                 .arg(QDir::toNativeSeparators(path), error));
        return false;
    }
    setCurrentFile(path);
    m_olderFileVersion = version < ProjectData::kFileFormatVersion ? version : 0;
    // Convert older files right away. Their developers move to the shared list,
    // which has to be on disk before they disappear from the project file.
    if (m_olderFileVersion > 0 && saveShared())
        saveTo(m_data, path);
    updateDisplay();
    return true;
}

bool MainWindow::backupOlderFile()
{
    const QString backup = QString("%1.v%2.bak").arg(m_path).arg(m_olderFileVersion);
    if (QFileInfo::exists(backup) || QFile::copy(m_path, backup))
        return true;
    QMessageBox::warning(this, tr("Fehler beim Speichern"),
                         tr("Die Sicherungskopie %1 konnte nicht erstellt werden. "
                            "Das Projekt wurde nicht gespeichert.")
                             .arg(QDir::toNativeSeparators(backup)));
    return false;
}

bool MainWindow::saveTo(const ProjectData &data, const QString &path)
{
    // Keep the original before converting it to the current file format.
    if (m_olderFileVersion > 0 && path == m_path && !backupOlderFile())
        return false;
    QString error;
    if (!data.save(path, &error)) {
        QMessageBox::warning(this, tr("Fehler beim Speichern"),
                             tr("Datei %1 konnte nicht gespeichert werden:\n%2")
                                 .arg(QDir::toNativeSeparators(path), error));
        return false;
    }
    m_data = data;
    m_olderFileVersion = 0;
    setCurrentFile(path);
    return true;
}

void MainWindow::setCurrentFile(const QString &path)
{
    m_path = path;
    m_savedProject = m_data.projectToJson();
    QSettings().setValue(kLastFileKey, path);
    updateDisplay();
}

void MainWindow::loadShared()
{
    for (SharedList &list : m_shared) {
        const QString path = m_dataDir + "/" + list.fileName;
        QString error;
        if (QFileInfo::exists(path) && !(m_data.*list.load)(path, &error)) {
            list.damaged = true;
            QMessageBox::warning(
                this, tr("Fehler beim Laden"),
                tr("%1 konnten nicht geladen werden:\n%2").arg(list.label, error));
        }
        list.saved = (m_data.*list.toJson)();
    }
}

// Saves the lists that have changed.
bool MainWindow::saveShared()
{
    bool ok = true;
    for (SharedList &list : m_shared) {
        if ((m_data.*list.toJson)() != list.saved && !saveShared(list))
            ok = false;
    }
    return ok;
}

bool MainWindow::saveShared(SharedList &list)
{
    const QString path = m_dataDir + "/" + list.fileName;
    // Never overwrite a file that could not be read without keeping a copy.
    if (list.damaged) {
        const QString backup =
            path + QDateTime::currentDateTime().toString("'.'yyyyMMdd_HHmmss'.bak'");
        if (!QFile::copy(path, backup)) {
            QMessageBox::warning(this, tr("Fehler beim Speichern"),
                                 tr("Die beschädigte Datei %1 konnte nicht gesichert werden. "
                                    "%2 wurden nicht gespeichert.")
                                     .arg(QDir::toNativeSeparators(path), list.label));
            return false;
        }
        list.damaged = false;
    }
    QString error;
    if (!(m_data.*list.save)(path, &error)) {
        QMessageBox::warning(
            this, tr("Fehler beim Speichern"),
            tr("%1 konnten nicht gespeichert werden:\n%2").arg(list.label, error));
        return false;
    }
    list.saved = (m_data.*list.toJson)();
    return true;
}

void MainWindow::newProject()
{
    if (!maybeSave())
        return;
    const QString path = QFileDialog::getSaveFileName(this, tr("Neues Projekt erstellen"),
                                                      m_dataDir, tr("JSON-Dateien (*.json)"));
    if (path.isEmpty())
        return;
    ProjectData fresh;
    fresh.skills = m_data.skills;
    fresh.storyStatuses = m_data.storyStatuses;
    fresh.developers = m_data.developers;
    saveTo(fresh, path);
}

void MainWindow::openProject()
{
    if (!maybeSave())
        return;
    const QString path = QFileDialog::getOpenFileName(this, tr("Projekt öffnen"),
                                                      m_path.isEmpty() ? m_dataDir : m_path,
                                                      tr("JSON-Dateien (*.json)"));
    if (!path.isEmpty())
        loadFrom(path);
}

bool MainWindow::save()
{
    if (m_path.isEmpty())
        return saveAs();
    return saveShared() && saveTo(m_data, m_path);
}

bool MainWindow::saveAs()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("Projekt speichern unter"),
                                                      m_path.isEmpty() ? m_dataDir : m_path,
                                                      tr("JSON-Dateien (*.json)"));
    return !path.isEmpty() && saveShared() && saveTo(m_data, path);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}
