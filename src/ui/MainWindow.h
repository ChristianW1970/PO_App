#pragma once

#include "ProjectData.h"

#include <QKeySequence>
#include <QMainWindow>

#include <functional>

class EditDialog;
class QMenu;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    // dataDir holds the list of skills and is the default folder for projects.
    explicit MainWindow(const QString &dataDir, QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void createMenus();
    void addItem(QMenu *menu, const QString &text, const QList<QKeySequence> &shortcuts,
                 const std::function<void()> &handler);
    // Runs a dialog that edits m_data.
    void run(EditDialog &&dialog);
    void dataChanged();
    void updateDisplay();
    bool isDirty() const;

    bool maybeSave();
    bool loadFrom(const QString &path);
    bool saveTo(const ProjectData &data, const QString &path);
    bool backupOlderFile();
    void setCurrentFile(const QString &path);
    void loadShared();
    bool saveShared();

    void newProject();
    void openProject();
    bool save();
    bool saveAs();

    // List that is shared by all projects and kept in its own file.
    struct SharedList {
        QString fileName;
        QString label;
        bool (ProjectData::*load)(const QString &path, QString *errorMessage);
        bool (ProjectData::*save)(const QString &path, QString *errorMessage) const;
        QJsonObject (ProjectData::*toJson)() const;
        QJsonObject saved = {};   // state of the file on disk
        bool damaged = false;     // the file exists but could not be read
    };
    bool saveShared(SharedList &list);

    QString m_dataDir;
    ProjectData m_data;
    QList<SharedList> m_shared;
    // State of the project file on disk, used to detect unsaved changes.
    QJsonObject m_savedProject;
    // Version of the opened file if it is older than the current format, else 0.
    int m_olderFileVersion = 0;
    // Empty if there is no usable file and the user has to choose one.
    QString m_path;
};
