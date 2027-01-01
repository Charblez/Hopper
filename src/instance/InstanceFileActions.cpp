//---------------------------------------------------------------------------
// Filename: InstanceFileActions.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "InstanceFileActions.h"
//---------------------------------------------------------------------------

#include <QFileInfo>
#include <QImage>
#include <QObject>
#include <algorithm>

#include "../core/Logging.h"
#include "GameInstance.h"
#include "InstanceMetadata.h"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool InstanceFileActions::createFolder(const QDir& arg_parentDir, const QString& arg_folderName, QString& arg_error)
{
    if(!arg_parentDir.exists())
    {
        if(arg_parentDir.mkpath(".")) qCWarning(CORE) << "Instances dir missing. Recreated";
        else qCWarning(CORE) << "Couldn't create missing instances dir:" << arg_parentDir.absolutePath();
    }

    //Names such as ".." or blanks resolve to the parent dir or its parent,
    //which cleanup and deletion would then remove. Windows also drops trailing
    //dots, so "a." would open the folder of "a"
    const QString folderPath = QDir::cleanPath(arg_parentDir.absoluteFilePath(arg_folderName));
    if(arg_folderName.isEmpty() || arg_folderName.endsWith('.')
       || QFileInfo(folderPath).path() != QDir::cleanPath(arg_parentDir.absolutePath()))
    {
        arg_error = QObject::tr("The name can't be used as a folder name");
        return false;
    }

    const QStringList folders = arg_parentDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    if(folders.contains(arg_folderName, Qt::CaseInsensitive))
    {
        arg_error = QObject::tr("A folder with that name already exists");
        return false;
    }

    if(!arg_parentDir.mkpath(arg_folderName))
    {
        arg_error = QObject::tr("Couldn't create the folder");
        return false;
    }
    return true;
}

bool InstanceFileActions::rename(GameInstance& arg_instance, const QString& arg_name, QString& arg_error)
{
    const QString oldName = arg_instance.name();
    arg_instance.setName(arg_name);
    if(!InstanceMetadata::save(arg_instance))
    {
        arg_instance.setName(oldName);
        arg_error = QObject::tr("The metadata file could not be updated.");
        return false;
    }
    return true;
}

bool InstanceFileActions::changeJavaSettings(GameInstance& arg_instance,
                                               const QString& arg_javaBinary,
                                             int arg_javaXms,
                                             int arg_javaXmx,
                                             const QStringList& arg_javaArgs,
                                             QString& arg_error)
{
    const QString oldBinary = arg_instance.javaBinary();
    const int oldXms = arg_instance.javaXms();
    const int oldXmx = arg_instance.javaXmx();
    const QStringList oldArgs = arg_instance.javaArgs();

    arg_instance.setJavaBinary(arg_javaBinary);
    arg_instance.setJavaXms(arg_javaXms);
    arg_instance.setJavaXmx(arg_javaXmx);
    arg_instance.setJavaArgs(arg_javaArgs);
    if(!InstanceMetadata::save(arg_instance))
    {
        arg_instance.setJavaBinary(oldBinary);
        arg_instance.setJavaXms(oldXms);
        arg_instance.setJavaXmx(oldXmx);
        arg_instance.setJavaArgs(oldArgs);
        arg_error = QObject::tr("The metadata file could not be updated.");
        return false;
    }
    return true;
}

bool InstanceFileActions::writeIcons(const GameInstance& arg_instance, const QUrl& arg_source, QString& arg_error)
{
    //QML passes file URLs
    const QString sourcePath = arg_source.isLocalFile() ? arg_source.toLocalFile() : arg_source.toString();
    const QImage source(sourcePath);
    if(source.isNull())
    {
        arg_error = QObject::tr("The selected image could not be opened.");
        return false;
    }

    const int size = std::min(source.width(), source.height());
    const QImage square = source.copy((source.width() - size) / 2,
                                      (source.height() - size) / 2, size, size);
    const QImage minecraftIcon = square.scaled(64, 64, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    if(!square.save(arg_instance.dir().filePath("icon.png"), "PNG")
       || (!arg_instance.isClient() && !minecraftIcon.save(arg_instance.dir().filePath("server-icon.png"), "PNG")))
    {
        arg_error = QObject::tr("The new icon could not be saved.");
        return false;
    }
    return true;
}
