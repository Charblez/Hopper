//---------------------------------------------------------------------------
// Filename: LoaderInstallSteps.h
// Author: Charles Bassani
// Description: Gives client loader installers the downloading, hashing and
//              Java plumbing the server installers already use
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "../flavor/FlavorJarDownloader_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class LoaderInstallSteps : public FlavorJarDownloader_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Types
    //-----------------------------------------------------------------------
    using DataCallback = FlavorJarDownloader_Base::DataCallback;
    using DoneCallback = FlavorJarDownloader_Base::DoneCallback;
    using ProcessCallback = FlavorJarDownloader_Base::ProcessCallback;

    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit LoaderInstallSteps(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Callbacks no longer run once the steps failed, finished or were cancelled
    void start(const QString& arg_javaPath, const DoneCallback& arg_begin);
    void finish();
    void fail(const QString& arg_reason);

    //Runs the next step from the event loop, so many quick ones in a row
    //neither freeze the window nor nest
    void later(const DoneCallback& arg_step);

    void fetch(const QString& arg_url, const DataCallback& arg_onDone);

    //Creates the destination's folder
    void downloadFile(const QString& arg_url, const QString& arg_destination,
                      const QByteArray& arg_sha1, const DoneCallback& arg_onDone);
    void runJava(const QStringList& arg_arguments, const QString& arg_workingDir,
                 const ProcessCallback& arg_onFinished);
    QString javaOutputTail() const;

protected:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    void mf_start() override;

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    DoneCallback m_begin;
    QString m_hint;         //What to do when the running step fails by itself
    quint64 m_run = 0;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void failed(const QString& arg_reason);
};
