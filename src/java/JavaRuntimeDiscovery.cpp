//---------------------------------------------------------------------------
// Filename: JavaRuntimeDiscovery.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "JavaRuntimeDiscovery.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QStringList>
#include <QThread>

#include "src/core/Logging.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#ifdef Q_OS_WIN
#define JAVA_EXECUTABLE "java.exe"
#else
#define JAVA_EXECUTABLE "java"
#endif

#define VERSION_TIMEOUT_MS 3000

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
QList<JavaRuntimeInfo> JavaRuntimeDiscovery::installedRuntimes()
{
    QList<JavaRuntimeInfo> runtimes;
    QSet<QString> seen;
    const QProcessEnvironment env = QProcessEnvironment::systemEnvironment();

    auto addRuntime = [&](const QString& arg_path, const QString& arg_source)
    {
        //Lets the app quit without waiting on every candidate
        if(QThread::currentThread()->isInterruptionRequested()) return;

        QString path = arg_path;
        if(path != "java")
        {
            const QFileInfo info(path);
            if(!info.isFile()) return;
            path = QDir::toNativeSeparators(info.absoluteFilePath());
        }

        const QString key = runtimeKey(path);
        if(seen.contains(key)) return;
        seen.insert(key);

        const QString version = versionOf(path);
        if(version.isEmpty()) return;

        runtimes.append({path, version, majorVersionOf(version), arg_source});
    };

    auto addJavaHome = [&](const QString& arg_home, const QString& arg_source)
    {
        if(arg_home.trimmed().isEmpty()) return;
        const QDir home(arg_home.trimmed());
        addRuntime(home.filePath(QString("bin/") + JAVA_EXECUTABLE), arg_source);
        addRuntime(home.filePath(QString("Contents/Home/bin/") + JAVA_EXECUTABLE), arg_source);
    };

    auto scanHomesUnder = [&](const QString& arg_root, const QString& arg_source)
    {
        const QDir root(arg_root);
        if(arg_root.isEmpty() || !root.exists()) return;
        for(const QFileInfo& info : root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
            addJavaHome(info.absoluteFilePath(), arg_source);
    };

    addRuntime("java", "PATH");
    addJavaHome(env.value("JAVA_HOME"), "JAVA_HOME");
    addJavaHome(env.value("JDK_HOME"), "JDK_HOME");
    addJavaHome(env.value("JRE_HOME"), "JRE_HOME");

    for(const QString& dir : env.value("PATH").split(QDir::listSeparator(), Qt::SkipEmptyParts))
        addRuntime(QDir(dir).filePath(JAVA_EXECUTABLE), "PATH");

#ifdef Q_OS_WIN
    for(const QString& programFiles : {env.value("ProgramFiles"), env.value("ProgramW6432"), env.value("ProgramFiles(x86)")})
    {
        if(programFiles.isEmpty()) continue;
        for(const QString& vendor : QStringList{"Java", "Eclipse Adoptium", "Microsoft", "Amazon Corretto",
                                                "BellSoft", "Zulu", "Semeru", "Eclipse Foundation"})
            scanHomesUnder(QDir(programFiles).filePath(vendor), "Installed");
    }
#else
    scanHomesUnder("/usr/lib/jvm", "Installed");
    scanHomesUnder("/usr/java", "Installed");
    scanHomesUnder("/Library/Java/JavaVirtualMachines", "Installed");
    scanHomesUnder("/opt/homebrew/opt", "Homebrew");
#endif
    scanHomesUnder(QDir::home().filePath(".jdks"), "User JDK");

    qCDebug(SERVER) << "Discovered" << runtimes.size() << "Java runtimes";
    return runtimes;
}

QString JavaRuntimeDiscovery::versionOf(const QString& arg_javaBinary)
{
    QProcess process;
    process.setProgram(arg_javaBinary);
    process.setArguments({"-version"});
    process.setProcessChannelMode(QProcess::MergedChannels);
    process.start();

    int waitedMs = 0;
    while(!process.waitForFinished(100))
    {
        waitedMs += 100;
        if(process.state() == QProcess::NotRunning) break;
        if(waitedMs >= VERSION_TIMEOUT_MS || QThread::currentThread()->isInterruptionRequested())
        {
            process.kill();
            process.waitForFinished(500);
            return {};
        }
    }

    //Local regexes avoid post-main __cxa_atexit races with background discovery threads
    //java -version prints: openjdk version "21.0.4" 2024-07-16
    const QRegularExpression versionRegex(R"(version\s+"([^"]+)\")");
    return versionRegex.match(QString::fromLocal8Bit(process.readAll())).captured(1);
}

int JavaRuntimeDiscovery::majorVersionOf(const QString& arg_version)
{
    const QRegularExpression numberRegex(R"(^(\d+)(?:\.(\d+))?)");
    const QRegularExpressionMatch match = numberRegex.match(arg_version);
    if(!match.hasMatch()) return -1;

    //Java 8 and older report as 1.x
    const int first = match.captured(1).toInt();
    return first == 1 && !match.captured(2).isEmpty() ? match.captured(2).toInt() : first;
}

QString JavaRuntimeDiscovery::runtimeKey(const QString& arg_path)
{
    if(arg_path == "java")
    {
        //The PATH default is the same runtime as the PATH entry it resolves to
        const QString resolved = QStandardPaths::findExecutable("java");
        if(resolved.isEmpty()) return arg_path;
        return runtimeKey(resolved);
    }

    const QFileInfo info(arg_path);
    const QString canonical = info.canonicalFilePath();
    return QDir::toNativeSeparators(canonical.isEmpty() ? info.absoluteFilePath() : canonical).toLower();
}
