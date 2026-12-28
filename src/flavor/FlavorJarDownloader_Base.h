//---------------------------------------------------------------------------
// Filename: FlavorJarDownloader_Base.h
// Author: Charles Bassani
// Description: Base class for jar downloader classes. Owns the network,
//              integrity and installer process plumbing; flavors only
//              describe the steps.
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QCryptographicHash>
#include <QDir>
#include <QPointer>
#include <QProcess>
#include <functional>

#include "../flavor/FlavorInfo.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class NetworkTicket;

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct FlavorInstallRequest
{
    QString version;        //Minecraft version
    QDir serverDir;         //Destination server folder
    FlavorInfo flavorInfo;  //Requested build/loader; unset means latest
    QString javaBinary;     //Runtime used by installers, empty for PATH java
};

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class FlavorJarDownloader_Base : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit FlavorJarDownloader_Base(QObject* argp_parent = nullptr);
    virtual ~FlavorJarDownloader_Base();

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    void download(const FlavorInstallRequest& arg_request);
    void cancel();

    //Flavor info with the build/loader that was actually installed
    FlavorInfo resolvedFlavorInfo() const;

protected:
    //-----------------------------------------------------------------------
    // Protected Types
    //-----------------------------------------------------------------------
    using DataCallback = std::function<void(const QByteArray&)>;
    using DoneCallback = std::function<void()>;
    using ProcessCallback = std::function<void(int arg_exitCode)>;

    //-----------------------------------------------------------------------
    // Virtual Functions
    //-----------------------------------------------------------------------
    //Begins the flavor's steps; m_request is set
    virtual void mf_start() = 0;

    //-----------------------------------------------------------------------
    // Protected Functions
    //-----------------------------------------------------------------------
    void mf_fetch(const QString& arg_url, const DataCallback& arg_onDone);

    //Downloads to a temporary file, verifies it when a hash is given, then
    //moves it into place
    void mf_downloadFile(const QString& arg_url,
                         const QString& arg_destination,
                         const DoneCallback& arg_onDone,
                         const QByteArray& arg_expectedHex = {},
                         QCryptographicHash::Algorithm arg_algorithm = QCryptographicHash::Sha256);

    //Downloads server.jar as the last step
    void mf_downloadServerJar(const QString& arg_url,
                              const QByteArray& arg_expectedHex = {},
                              QCryptographicHash::Algorithm arg_algorithm = QCryptographicHash::Sha256);

    //Runs the request's Java with the arguments, merging its output
    void mf_runJava(const QStringList& arg_arguments,
                    const QString& arg_workingDir,
                    const ProcessCallback& arg_onFinished);

    void mf_setStatus(const QString& arg_status);
    void mf_finish();
    void mf_fail(const QString& arg_reason);

    QString mf_jarPath() const;
    QString mf_javaProgram() const;
    QString mf_processOutputTail() const;

    //Creates the folder for the flavor's add-ons
    bool mf_ensureContentDir();

    //-----------------------------------------------------------------------
    // Protected Variables
    //-----------------------------------------------------------------------
    FlavorInstallRequest m_request;
    FlavorInfo m_resolvedFlavorInfo;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_stopActiveWork();
    bool mf_isCurrent(quint64 arg_generation) const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<NetworkTicket> mp_ticket;
    QPointer<QProcess> mp_process;
    QString m_processOutput;
    bool m_downloading = false;
    quint64 m_generation = 0;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void progress(qint64 arg_received, qint64 arg_total);
    void statusChanged(const QString& arg_status);
    void jarDownloaded();
    void jarDownloadFailed(const QString& arg_reason);
    void jarDownloadCancelled();
};
