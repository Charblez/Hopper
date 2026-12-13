//---------------------------------------------------------------------------
// Filename: Bootstrapper.h
// Author: Charles Bassani
// Description: Handles launching the application and loading everything
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QThread>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class Bootstrapper : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(int percentage READ percentage NOTIFY stateChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY stateChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY stateChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY stateChanged)

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit Bootstrapper(QObject* argp_parent = nullptr);
    ~Bootstrapper() override;

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE void boot();
    void shutdown();
    void registerQmlTypes();

    int percentage() const { return m_percentage; }
    QString statusText() const { return m_statusText; }
    QString errorText() const { return m_errorText; }
    bool ready() const { return m_ready; }

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_setProgress(int arg_percent, const QString& arg_msg);
    void mf_finish(const QString& arg_error);

    QThread* mp_worker = nullptr;
    int m_percentage = 0;
    QString m_statusText = tr("Starting Hopper");
    QString m_errorText;
    bool m_started = false;
    bool m_ready = false;
    bool m_stopping = false;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void progress(int arg_percent, const QString& arg_msg);
    void stateChanged();
    void finished();
    void failed(const QString& arg_reason);
};
