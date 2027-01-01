//---------------------------------------------------------------------------
// Filename: FakeProcessor.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FakeProcessor.h"
//---------------------------------------------------------------------------

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QThread>

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    bool write(const QString& path, const QByteArray& contents, QIODevice::OpenMode mode)
    {
        QFile file(path);
        return QDir().mkpath(QFileInfo(path).absolutePath()) && file.open(mode)
               && file.write(contents) == contents.size();
    }

    int run(const QStringList& arguments)
    {
        QTextStream output(stdout);
        for(const QString& path : arguments.value(0).split(QDir::listSeparator()))
        {
            if(QFile::exists(path)) continue;
            output << "No such jar: " << path << Qt::endl;
            return 2;
        }

        for(qsizetype i = 2; i < arguments.size();)
        {
            const QString action = arguments.at(i++);
            const QString target = arguments.value(i++);
            output << arguments.value(1) << " " << action << " " << target << Qt::endl;
            if(action == "fail") return 1;
            if(action == "hang")
            {
                if(!write(target, "started", QIODevice::WriteOnly)) return 3;
                QThread::sleep(30);
                return 0;
            }
            const QByteArray text = arguments.value(i++).toUtf8();
            if(action == "write" && !write(target, text, QIODevice::WriteOnly)) return 3;
            if(action == "log" && !write(target, text + "\n", QIODevice::Append)) return 3;
        }
        return 0;
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
std::optional<int> runFakeProcessor(int argc, char** argv)
{
    if(argc < 4 || qstrcmp(argv[1], "-cp") != 0) return std::nullopt;
    QCoreApplication app(argc, argv);
    return run(QCoreApplication::arguments().mid(2));
}
