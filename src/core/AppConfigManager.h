//---------------------------------------------------------------------------
// Filename: AppConfigManager.h
// Author: Charles Bassani
// Description: Handles the apps configuration settings
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

#include "src/core/AppConfig.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class AppConfigManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(QString activeTheme READ activeTheme WRITE setActiveTheme NOTIFY appConfigChanged)
    Q_PROPERTY(int defaultJavaXms READ defaultJavaXms WRITE setDefaultJavaXms NOTIFY appConfigChanged)
    Q_PROPERTY(int defaultJavaXmx READ defaultJavaXmx WRITE setDefaultJavaXmx NOTIFY appConfigChanged)
    Q_PROPERTY(QString defaultJavaBinary READ defaultJavaBinary WRITE setDefaultJavaBinary NOTIFY appConfigChanged)
    Q_PROPERTY(QStringList defaultJavaArgs READ defaultJavaArgs WRITE setDefaultJavaArgs NOTIFY appConfigChanged)
    Q_PROPERTY(QDir serversDir READ serversDir WRITE setServersDir NOTIFY appConfigChanged)
    Q_PROPERTY(int homePageCardSize READ homePageCardSize WRITE setHomePageCardSize NOTIFY homePageCardSizeChanged)
    Q_PROPERTY(int homePageSortMode READ homePageSortMode WRITE setHomePageSortMode NOTIFY homePageSortModeChanged)
    Q_PROPERTY(int homePageSortDir READ homePageSortDir WRITE setHomePageSortDir NOTIFY homePageSortDirChanged)
    Q_PROPERTY(bool unsavedChanges READ unsavedChanges NOTIFY unsavedChangesChanged)


public:
    //-----------------------------------------------------------------------
    // Singleton Setup
    //-----------------------------------------------------------------------
    AppConfigManager(const AppConfigManager&) = delete;
    AppConfigManager(AppConfigManager&&) = delete;
    AppConfigManager& operator=(const AppConfigManager&) = delete;
    AppConfigManager& operator=(AppConfigManager&&) = delete;
    static AppConfigManager& instance();

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE bool saveChanges();
    Q_INVOKABLE void undoChanges();

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    void init();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QString activeTheme() const;
    int defaultJavaXms() const;
    int defaultJavaXmx() const;
    QString defaultJavaBinary() const;
    QStringList defaultJavaArgs() const;
    QDir serversDir() const;
    int homePageCardSize() const;
    int homePageSortDir() const;
    int homePageSortMode() const;
    bool unsavedChanges() const;

    void setActiveTheme(const QString& arg_theme);
    void setDefaultJavaXms(const int arg_xms);
    void setDefaultJavaXmx(const int arg_xmx);
    void setDefaultJavaBinary(const QString& arg_binary);
    void setDefaultJavaArgs(const QStringList& arg_args);
    void setServersDir(const QDir& arg_dir);
    void setHomePageCardSize(const int arg_size);
    void setHomePageSortDir(const int arg_dir);
    void setHomePageSortMode(const int arg_mode);

private:
    //---------------------------------------------------------------------------
    // Private Constructors/Destructor
    //---------------------------------------------------------------------------
    explicit AppConfigManager(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    AppConfig m_activeConfig;
    AppConfig m_scratchPadConfig;
    bool m_unsavedChanges = false;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void unsavedChangesChanged();
    void appConfigChanged();
    void appConfigSaved();
    void appConfigSaveFailed(const QString& arg_reason);
    void homePageCardSizeChanged();
    void homePageSortDirChanged();
    void homePageSortModeChanged();
};
