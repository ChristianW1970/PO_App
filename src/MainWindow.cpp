#include "MainWindow.h"

#include "DeveloperListDialog.h"

#include <QAction>
#include <QCloseEvent>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeySequence>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>

namespace {
const char *const kLastFileKey = "lastFile";
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    // Developers are not shown here; they are managed via Data > Entwickler.
    auto *placeholder = new QLabel(tr("PO_App"), this);
    placeholder->setAlignment(Qt::AlignCenter);
    placeholder->setStyleSheet("color: gray; font-size: 24pt;");
    setCentralWidget(placeholder);

    createMenus();

    // Reopen the last used file, otherwise use the default location.
    QSettings settings;
    const QString lastFile = settings.value(kLastFileKey).toString();
    m_path = (!lastFile.isEmpty() && QFileInfo::exists(lastFile)) ? lastFile : defaultDataPath();
    if (QFileInfo::exists(m_path))
        loadFrom(m_path);

    updateTitle();
    updateStatus();
    resize(900, 500);
}

QString MainWindow::defaultDataPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
           + "/PO_App/po_app_data.json";
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu(tr("&Datei"));
    QAction *a = fileMenu->addAction(tr("&Neu..."), this, &MainWindow::newFile);
    a->setShortcut(QKeySequence::New);
    a = fileMenu->addAction(tr("&Oeffnen..."), this, &MainWindow::openFile);
    a->setShortcut(QKeySequence::Open);
    fileMenu->addSeparator();
    a = fileMenu->addAction(tr("&Speichern"), this, &MainWindow::save);
    a->setShortcut(QKeySequence::Save);
    a = fileMenu->addAction(tr("Speichern &unter..."), this, &MainWindow::saveAs);
    a->setShortcut(QKeySequence(tr("Ctrl+Shift+S")));
    fileMenu->addSeparator();
    a = fileMenu->addAction(tr("&Beenden"), this, &QWidget::close);
    a->setShortcut(QKeySequence(tr("Ctrl+Q")));

    QMenu *dataMenu = menuBar()->addMenu(tr("Da&ta"));
    QMenu *devMenu = dataMenu->addMenu(tr("&Entwickler"));
    a = devMenu->addAction(tr("&Aktive..."), this, [this] { showDevelopers(true); });
    a->setShortcut(QKeySequence(tr("Ctrl+Shift+A")));
    a = devMenu->addAction(tr("&Inaktive..."), this, [this] { showDevelopers(false); });
    a->setShortcut(QKeySequence(tr("Ctrl+Shift+I")));
}

void MainWindow::showDevelopers(bool active)
{
    DeveloperListDialog dialog(m_data, active, this);
    connect(&dialog, &DeveloperListDialog::dataModified, this, [this] {
        setDirty(true);
        updateStatus();
    });
    dialog.exec();
}

void MainWindow::updateTitle()
{
    setWindowTitle(QString("%1%2 - PO_App")
                       .arg(QDir::toNativeSeparators(m_path), m_dirty ? " *" : ""));
}

void MainWindow::updateStatus()
{
    statusBar()->showMessage(tr("Entwickler: %1 aktiv, %2 inaktiv")
                                 .arg(m_data.developerCount(true))
                                 .arg(m_data.developerCount(false)));
}

void MainWindow::setDirty(bool dirty)
{
    m_dirty = dirty;
    updateTitle();
}

bool MainWindow::maybeSave()
{
    if (!m_dirty)
        return true;
    const auto answer = QMessageBox::question(
        this, tr("Ungespeicherte Aenderungen"),
        tr("Es gibt ungespeicherte Aenderungen. Jetzt speichern?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    if (answer == QMessageBox::Save)
        return save();
    return answer == QMessageBox::Discard;
}

bool MainWindow::loadFrom(const QString &path)
{
    ProjectData loaded;
    QString error;
    if (!loaded.load(path, &error)) {
        QMessageBox::warning(this, tr("Fehler beim Laden"),
                             tr("Datei %1 konnte nicht geladen werden:\n%2")
                                 .arg(QDir::toNativeSeparators(path), error));
        return false;
    }
    m_data = loaded;
    m_data.sortDevelopersByName();
    m_path = path;
    rememberPath(path);
    setDirty(false);
    updateStatus();
    return true;
}

bool MainWindow::saveTo(const QString &path)
{
    QString error;
    if (!m_data.save(path, &error)) {
        QMessageBox::warning(this, tr("Fehler beim Speichern"),
                             tr("Datei %1 konnte nicht gespeichert werden:\n%2")
                                 .arg(QDir::toNativeSeparators(path), error));
        return false;
    }
    m_path = path;
    rememberPath(path);
    setDirty(false);
    return true;
}

void MainWindow::rememberPath(const QString &path)
{
    QSettings().setValue(kLastFileKey, path);
}

void MainWindow::newFile()
{
    if (!maybeSave())
        return;
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Neue Datei"), QFileInfo(m_path).absolutePath(), tr("JSON-Dateien (*.json)"));
    if (path.isEmpty())
        return;
    m_data.clear();
    updateStatus();
    saveTo(path);
}

void MainWindow::openFile()
{
    if (!maybeSave())
        return;
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Datei oeffnen"), QFileInfo(m_path).absolutePath(), tr("JSON-Dateien (*.json)"));
    if (!path.isEmpty())
        loadFrom(path);
}

bool MainWindow::save()
{
    return saveTo(m_path);
}

bool MainWindow::saveAs()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("Speichern unter"), m_path,
                                                      tr("JSON-Dateien (*.json)"));
    if (path.isEmpty())
        return false;
    return saveTo(path);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}
