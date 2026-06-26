//---------------------------------------------------------------------------
// Filename: FileSystemStager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FileSystemStager.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

#include "src/core/AppConfig.h"
#include "src/core/JsonAppConfigHandler.h"
#include "src/core/Logging.h"
#include "src/theme/Theme.h"
#include "src/theme/JsonThemeHandler.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
FileSystemStager::FileSystemStager(QObject *argp_parent)
    : QObject(argp_parent) {}

void FileSystemStager::stage()
{
    QStringList directories = {
        "config", "themes", "logs", "cache", "temp"
    };

    QDir baseDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));

    for(const QString& dir : directories)
    {
        if(!baseDir.mkpath(baseDir.filePath(dir)))
        {
            qCFatal(CORE) << "Couldn't create app directory: " + dir;
            return;
        }
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void FileSystemStager::validate()
{
    mf_ensureDir("themes");
    if(!mf_validateDefaultTheme())
    {
        Theme darkTheme = {
            .name          = "default",
            .contrast      = QColor(0xFFf4f7f8),
            .contrastDull  = QColor(0xFF8b969b),
            .highlight     = QColor(0xFFff7a3d),
            .primary0      = QColor(0xFFff7a3d),
            .primary1      = QColor(0xFFff9a5f),
            .primary2      = QColor(0xFFffc08a),
            .primaryFill   = QColor(0x26ff7a3d),
            .surface0      = QColor(0xFF111315),
            .surface1      = QColor(0xFF181c20),
            .surface2      = QColor(0xFF22282d),
            .good          = QColor(0xFF58c78a),
            .goodFill      = QColor(0x2938a663),
            .warning       = QColor(0xFFe0b84d),
            .warningFill   = QColor(0x26d99e2e),
            .bad           = QColor(0xFFee6666),
            .badFill       = QColor(0x24e63838),
            .danger        = QColor(0xFFee6666),
            .dangerFill    = QColor(0x24e63838),
            .font          = QFont("Segoe UI Variable"),
            .outerRadiusPx = 16,
            .innerRadiusPx = 8,
            .borderWidthPx = 2,
            .fieldHeightPx = 40
        };

        JsonThemeHandler::saveTheme(darkTheme);
    }

    mf_ensureDir("config");
    if(!mf_validateAppConfig())
    {
        AppConfig defaultConfig = {
            .activeTheme = "default",
            .defaultJavaXms = 1024,
            .defaultJavaXmx = 2048,
            .defaultJavaBinary = "",
            .defaultJavaArgs = {}
        };

        JsonAppConfigHandler::saveAppConfig(defaultConfig);
    }
}

void FileSystemStager::mf_ensureDir(const QString& arg_dir)
{
    QDir dir(QCoreApplication::applicationDirPath() + "/" + arg_dir);

    if(!dir.exists())
    {
        dir.mkpath(".");
        qCDebug(FS) << "Created " + arg_dir + " directory at: " << dir.absolutePath();
    }
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
bool FileSystemStager::mf_validateDefaultTheme()
{
    QFile defaultThemeFile(QCoreApplication::applicationDirPath() + "/themes/default.json");

    //Check if file exists
    if(!defaultThemeFile.exists())
    {
        qCCritical(THEME).noquote() << "Couldn't find default.json json";
        return false;
    }

    if(!defaultThemeFile.open(QIODevice::ReadOnly))
    {
        qCCritical(THEME).noquote() << "Couldn't open default.json for reading";
        defaultThemeFile.close();
        return false;
    }

    QJsonDocument doc = QJsonDocument::fromJson(defaultThemeFile.readAll());
    if(!doc.isObject())
    {
        qCCritical(THEME) << "default.json root is not an object";
        defaultThemeFile.close();
        return false;
    }

    QJsonObject obj = doc.object();

    //Check to make sure all values are present
    QStringList requiredKeys = {
        "name", "contrast", "contrast_dull", "highlight", "primary0", "primary1",
        "primary2", "primary_fill", "surface0", "surface1", "surface2", "good",
        "good_fill", "warning", "warning_fill", "bad", "bad_fill", "danger",
        "danger_fill", "font", "outer_radius_px", "inner_radius_px",
        "border_width_px", "field_height_px"
    };

    for(const QString &key : requiredKeys)
    {
        if(!obj.contains(key) || obj.value(key).isNull())
        {
            qCWarning(THEME) << "default.json invalid: Missing key -> " << key;
            defaultThemeFile.close();
            return false;
        }
    }

    return true;
}

bool FileSystemStager::mf_validateAppConfig()
{
    QFile appConfigFile(QCoreApplication::applicationDirPath() + "/config/app_config.json");

    //Check if file exists
    if(!appConfigFile.exists())
    {
        qCCritical(THEME).noquote() << "Couldn't find app_config.json";
        return false;
    }

    if(!appConfigFile.open(QIODevice::ReadOnly))
    {
        qCCritical(THEME).noquote() << "Couldn't open app_config.json for reading";
        appConfigFile.close();
        return false;
    }

    QJsonDocument doc = QJsonDocument::fromJson(appConfigFile.readAll());
    if(!doc.isObject())
    {
        qCCritical(THEME) << "app_config.json root is not an object";
        appConfigFile.close();
        return false;
    }

    QJsonObject obj = doc.object();

    //Check to make sure all values are present
    QStringList requiredKeys = {
        "active_theme", "default_java_xms", "default_java_xmx", "default_java_binary",
        "default_java_args"
    };

    for(const QString &key : requiredKeys)
    {
        if(!obj.contains(key) || obj.value(key).isNull())
        {
            qCWarning(THEME) << "app_config.json invalid: Missing key -> " << key;
            appConfigFile.close();
            return false;
        }
    }

    return true;
}