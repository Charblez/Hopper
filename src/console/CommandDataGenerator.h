//---------------------------------------------------------------------------
// Filename: CommandDataGenerator.h
// Author: Charles Bassani
// Description: Runs mc's data generator to produce the command and
//              registry reports for a vanilla server jar
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QPointer>
#include <QProcess>
#include <QTimer>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class CommandDataGenerator : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit CommandDataGenerator(QObject* argp_parent = nullptr);
    ~CommandDataGenerator() override;

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Writes into arg_workDir, which should be empty and disposable
    void generate(const QString& arg_jarPath, const QString& arg_workDir, const QString& arg_javaBinary);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    //1.18+ jars bundle the game; older ones expose it on the classpath
    void mf_run(bool arg_useClasspath);
    void mf_onFinished(bool arg_useClasspath, int arg_exitCode);
    QString mf_findReport(const QString& arg_fileName) const;
    void mf_fail(const QString& arg_reason);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_jarPath;
    QString m_workDir;
    QString m_javaBinary;
    QPointer<QProcess> mp_process;
    QTimer m_watchdog;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void finished(const QString& arg_commandsPath, const QString& arg_registriesPath);
    void failed(const QString& arg_reason);
};
