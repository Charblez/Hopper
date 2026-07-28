//---------------------------------------------------------------------------
// Filename: Logging.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "Logging.h"
//---------------------------------------------------------------------------

#include <QDateTime>
#include <QTextStream>
#include <QThread>

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define LOG_CATEGORY_TEXT_WIDTH 12

//---------------------------------------------------------------------------
// Qt Macros
//---------------------------------------------------------------------------
Q_LOGGING_CATEGORY(CORE, "CORE");
Q_LOGGING_CATEGORY(SQL, "SQL");
Q_LOGGING_CATEGORY(NETWORK, "NETWORK");
Q_LOGGING_CATEGORY(FS, "FILESYSTEM");
Q_LOGGING_CATEGORY(SERVER, "SERVER");
Q_LOGGING_CATEGORY(THEME, "THEME");
Q_LOGGING_CATEGORY(DB, "DATABASE");
Q_LOGGING_CATEGORY(TEST, "TEST");

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void customMessagePattern(QtMsgType arg_type,
                          const QMessageLogContext &arg_ctx,
                          const QString &arg_msg)
{
    //Timestamp + TID
    const QString time = QDateTime::currentDateTime().toString("h:mm:ss");
    const quintptr tid = reinterpret_cast<quintptr>(QThread::currentThreadId());

    //Build fixed width category
    QString catText = '[' + QString::fromLatin1(arg_ctx.category) + ']';
    catText = catText.leftJustified(LOG_CATEGORY_TEXT_WIDTH, ' ');

    //Log color
    QString resetColor = "\033[37m";
    QString levelColor;
    switch(arg_type)
    {
        case QtDebugMsg:    levelColor = "\033[34m"; break;
        case QtInfoMsg:     levelColor = "\033[32m"; break;
        case QtWarningMsg:  levelColor = "\033[33m"; break;
        case QtCriticalMsg: levelColor = "\033[31m"; break;
        case QtFatalMsg:    levelColor = "\033[31;1m"; break;
        default:            levelColor = resetColor; break;
    }

    const QString plainLine = '[' + time + "] "
                              + "[TID " + QString::number(tid) + "] "
                              + catText + ' '
                              + arg_msg + '\n';

    //Build and send message
    QTextStream stream(stderr);
    stream << levelColor
           << '[' << time << "] "
           << "[TID " << QString::number(tid) << "] "
           << catText << ' '
           << arg_msg
           << resetColor
           << '\n';

    stream.flush();

    stream.flush();

    if(arg_type == QtFatalMsg) abort();
}
