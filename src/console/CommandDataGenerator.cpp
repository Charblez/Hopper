//---------------------------------------------------------------------------
// Filename: CommandDataGenerator.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "CommandDataGenerator.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>

#include "src/core/Logging.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define GENERATOR_TIMEOUT_MS (3 * 60 * 1000)

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
CommandDataGenerator::CommandDataGenerator(QObject* argp_parent)
    : QObject(argp_parent)
{
    m_watchdog.setSingleShot(true);
    m_watchdog.setInterval(GENERATOR_TIMEOUT_MS);
    QObject::connect(&m_watchdog, &QTimer::timeout, this, [this]()
    {
        mf_fail(tr("The data generator took too long."));
    });
}

CommandDataGenerator::~CommandDataGenerator()
{
    if(mp_process)
    {
        mp_process->disconnect(this);
        mp_process->kill();
        mp_process->waitForFinished(1000);
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void CommandDataGenerator::generate(const QString& arg_jarPath, const QString& arg_workDir, const QString& arg_javaBinary)
{
    m_jarPath = QFileInfo(arg_jarPath).absoluteFilePath();
    m_workDir = arg_workDir;
    m_javaBinary = arg_javaBinary.trimmed().isEmpty() ? QStringLiteral("java") : arg_javaBinary.trimmed();

    if(!QFileInfo::exists(m_jarPath))
    {
        mf_fail(tr("No server jar to generate command data from."));
        return;
    }

    QDir(m_workDir).removeRecursively();
    if(!QDir().mkpath(m_workDir))
    {
        mf_fail(tr("Couldn't create a folder for command data."));
        return;
    }

    m_watchdog.start();
    mf_run(false);
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void CommandDataGenerator::mf_run(bool arg_useClasspath)
{
    mp_process = new QProcess(this);
    mp_process->setProgram(m_javaBinary);
    mp_process->setWorkingDirectory(m_workDir);
    mp_process->setProcessChannelMode(QProcess::MergedChannels);
    mp_process->setArguments(arg_useClasspath
                             ? QStringList{"-cp", m_jarPath, "net.minecraft.data.Main", "--reports"}
                             : QStringList{"-DbundlerMainClass=net.minecraft.data.Main", "-jar", m_jarPath, "--reports"});

    QProcess* p_process = mp_process;
    QObject::connect(p_process, &QProcess::finished, this,
                     [this, p_process, arg_useClasspath](int arg_exitCode)
    {
        p_process->deleteLater();
        mf_onFinished(arg_useClasspath, arg_exitCode);
    });

    QObject::connect(p_process, &QProcess::errorOccurred, this,
                     [this, p_process](QProcess::ProcessError arg_error)
    {
        if(arg_error != QProcess::FailedToStart) return;
        p_process->deleteLater();
        mf_fail(tr("Couldn't start Java: %1").arg(p_process->errorString()));
    });

    qCDebug(SERVER) << "Generating command data with" << m_javaBinary << mp_process->arguments();
    p_process->start();
}

void CommandDataGenerator::mf_onFinished(bool arg_useClasspath, int arg_exitCode)
{
    const QString commandsPath = mf_findReport("commands.json");
    if(commandsPath.isEmpty())
    {
        if(!arg_useClasspath)
        {
            mf_run(true);
            return;
        }
        mf_fail(tr("The data generator didn't produce command data (exit code %1).").arg(arg_exitCode));
        return;
    }

    m_watchdog.stop();
    emit finished(commandsPath, mf_findReport("registries.json"));
}

QString CommandDataGenerator::mf_findReport(const QString& arg_fileName) const
{
    QDirIterator it(m_workDir, {arg_fileName}, QDir::Files, QDirIterator::Subdirectories);
    while(it.hasNext())
    {
        const QString path = it.next();
        if(QDir::fromNativeSeparators(path).contains("/reports/")) return path;
    }
    return {};
}

void CommandDataGenerator::mf_fail(const QString& arg_reason)
{
    m_watchdog.stop();
    if(mp_process)
    {
        mp_process->disconnect(this);
        mp_process->kill();
        mp_process->deleteLater();
        mp_process = nullptr;
    }

    qCWarning(SERVER) << "Command data generation failed:" << arg_reason;
    emit failed(arg_reason);
}
