#pragma once

#include "ProjectData.h"

#include <QMainWindow>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void createMenus();
    void updateTitle();
    void updateStatus();
    void setDirty(bool dirty);

    bool maybeSave();
    bool loadFrom(const QString &path);
    bool saveTo(const QString &path);
    void rememberPath(const QString &path);

    void newFile();
    void openFile();
    bool save();
    bool saveAs();

    void showDevelopers(bool active);

    static QString defaultDataPath();

    ProjectData m_data;
    QString m_path;
    bool m_dirty = false;
};
