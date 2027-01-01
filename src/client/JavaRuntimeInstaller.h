//---------------------------------------------------------------------------
// Filename: JavaRuntimeInstaller.h
// Author: Charles Bassani
// Description: Installs the Java runtime Mojang ships for a game version, or
//              finds an installed Java where Mojang has none
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QJsonObject>
#include <QMetaObject>
#include <QObject>
#include <QString>

#include "GameFileDownloader.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class JavaRuntimeInstaller : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit JavaRuntimeInstaller(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Ends with finished or failed, unless cancelled. Needs no connection
    //once the runtime is complete.
    void start(const QString& arg_component, int arg_major);
    void cancel();

    //Name Mojang's list has for this system, empty when it has none
    static QString platform();

    //Mojang's download for a component, using an emulated runtime where the
    //platform has no own one. Empty when there is none.
    static QJsonObject findRuntime(const QJsonObject& arg_list, const QString& arg_platform,
                                   const QString& arg_component);

    //Tests only: an empty URL restores the default
    static void setListUrl(const QString& arg_url);

private:
    //-----------------------------------------------------------------------
    // Private Types
    //-----------------------------------------------------------------------
    enum class eStep { LIST, MANIFEST, FILES };

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_onDownloaded();
    void mf_readList();
    void mf_readManifest();
    void mf_complete();
    void mf_useInstalledJava();
    QString mf_javaPath() const;
    void mf_fail(const QString& arg_reason);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    GameFileDownloader m_downloader;
    eStep m_step = eStep::LIST;
    QString m_component;
    int m_major = -1;
    QString m_root;             //Folder the runtime goes into
    QJsonObject m_files;        //Mojang's manifest, by relative path
    QMetaObject::Connection m_scan;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void progress(qint64 arg_done, qint64 arg_total);
    void finished(const QString& arg_javaPath);
    void failed(const QString& arg_reason);
};
