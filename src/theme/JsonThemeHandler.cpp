//---------------------------------------------------------------------------
// Filename: JsonThemeHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "JsonThemeHandler.h"
//---------------------------------------------------------------------------

#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

#include "src/core/Logging.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
JsonThemeHandler::JsonThemeHandler(QObject* argp_parent)
    : QObject(argp_parent) {}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
QStringList JsonThemeHandler::getThemes()
{
    //Ensure themes dir exists
    QDir themesDir = mf_checkThemeFolderExistance();

    //Return json files in directory
    QStringList ret;
    QFileInfoList fileList = themesDir.entryInfoList({"*.json"}, QDir::Files | QDir::NoDotAndDotDot);
    ret.reserve(fileList.size());

    //Store file names
    for(const QFileInfo& info : fileList)
    {
        ret.append(info.baseName().toLower());
    }

    qCDebug(THEME) << "Found" << ret.size() << "theme(s)";

    return ret;
}

void JsonThemeHandler::saveTheme(Theme &arg_theme)
{
    //Ensure themes dir exists
    QDir themesDir = mf_checkThemeFolderExistance();
    QString themeName = arg_theme.name.toLower();

    if(themeName.isEmpty())
    {
        qCCritical(THEME) << "Theme name empty. Cannot save";
        return;
    }

    QFile jsonFile(themesDir.absoluteFilePath(themeName + ".json"));
    if(!jsonFile.open(QIODevice::WriteOnly))
    {
        qCCritical(THEME).noquote() << "Cannot open " << themeName + ".json" << "for writing";
        return;
    }

    QJsonDocument doc;
    QJsonObject obj;

    obj.insert("name", arg_theme.name);
    obj.insert("contrast", arg_theme.contrast.name(QColor::HexArgb));
    obj.insert("contrast_dull", arg_theme.contrastDull.name(QColor::HexArgb));
    obj.insert("highlight", arg_theme.highlight.name(QColor::HexArgb));
    obj.insert("primary0", arg_theme.primary0.name(QColor::HexArgb));
    obj.insert("primary1", arg_theme.primary1.name(QColor::HexArgb));
    obj.insert("primary2", arg_theme.primary2.name(QColor::HexArgb));
    obj.insert("primary_fill", arg_theme.primaryFill.name(QColor::HexArgb));
    obj.insert("surface0", arg_theme.surface0.name(QColor::HexArgb));
    obj.insert("surface1", arg_theme.surface1.name(QColor::HexArgb));
    obj.insert("surface2", arg_theme.surface2.name(QColor::HexArgb));
    obj.insert("good", arg_theme.good.name(QColor::HexArgb));
    obj.insert("good_fill", arg_theme.goodFill.name(QColor::HexArgb));
    obj.insert("warning", arg_theme.warning.name(QColor::HexArgb));
    obj.insert("warning_fill", arg_theme.warningFill.name(QColor::HexArgb));
    obj.insert("bad", arg_theme.bad.name(QColor::HexArgb));
    obj.insert("bad_fill", arg_theme.badFill.name(QColor::HexArgb));
    obj.insert("danger", arg_theme.danger.name(QColor::HexArgb));
    obj.insert("danger_fill", arg_theme.dangerFill.name(QColor::HexArgb));
    obj.insert("font", arg_theme.font.toString());
    obj.insert("outer_radius_px", arg_theme.outerRadiusPx);
    obj.insert("inner_radius_px", arg_theme.innerRadiusPx);
    obj.insert("border_width_px", arg_theme.borderWidthPx);
    obj.insert("field_height_px", arg_theme.fieldHeightPx);

    doc.setObject(obj);

    if(!jsonFile.write(doc.toJson()))
    {
        jsonFile.close();
        qCCritical(THEME).noquote() << "Couldn't write theme data to" << themeName + ".json";
        return;
    }

    jsonFile.close();
    qCDebug(THEME).noquote() << "Wrote theme data to" << themeName + ".json";
}

bool JsonThemeHandler::loadTheme(Theme &arg_theme, const QString &arg_themeName)
{
    //Ensure themes dir exists
    QDir themesDir = mf_checkThemeFolderExistance();
    QString themeName = arg_themeName.toLower();

    //Get json files in directory
    QStringList files;
    QFileInfoList fileList = themesDir.entryInfoList({"*.json"}, QDir::Files | QDir::NoDotAndDotDot);
    files.reserve(fileList.size());

    //Store file names
    for(const QFileInfo& info : fileList)
    {
        files.append(info.baseName().toLower());
    }

    //Check if file exists
    if(!files.contains(themeName))
    {
        qCCritical(THEME).noquote() << "Couldn't find" << themeName + ".json";
        return false;
    }

    QFile jsonFile(themesDir.absoluteFilePath(themeName + ".json"));
    if(!jsonFile.open(QIODevice::ReadOnly))
    {
        qCCritical(THEME).noquote() << "Couldn't open" << themeName + ".json" << "for reading";
        jsonFile.close();
        return false;
    }

    QJsonDocument doc = QJsonDocument::fromJson(jsonFile.readAll());
    if(!doc.isObject())
    {
        qCCritical(THEME).noquote() << themeName + ".json" << "is not an object";
        jsonFile.close();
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
            qCWarning(THEME) << "Failed to load theme" << themeName << ": Missing key -> " << key;
            jsonFile.close();
            return false;
        }
    }

    arg_theme.name         = obj.value("name").toString();
    arg_theme.contrast     = QColor(obj.value("contrast").toString());
    arg_theme.contrastDull = QColor(obj.value("contrast_dull").toString());
    arg_theme.highlight    = QColor(obj.value("highlight").toString());
    arg_theme.primary0     = QColor(obj.value("primary0").toString());
    arg_theme.primary1     = QColor(obj.value("primary1").toString());
    arg_theme.primary2     = QColor(obj.value("primary2").toString());
    arg_theme.primaryFill  = QColor(obj.value("primary_fill").toString());
    arg_theme.surface0     = QColor(obj.value("surface0").toString());
    arg_theme.surface1     = QColor(obj.value("surface1").toString());
    arg_theme.surface2     = QColor(obj.value("surface2").toString());
    arg_theme.good         = QColor(obj.value("good").toString());
    arg_theme.goodFill     = QColor(obj.value("good_fill").toString());
    arg_theme.warning      = QColor(obj.value("warning").toString());
    arg_theme.warningFill  = QColor(obj.value("warning_fill").toString());
    arg_theme.bad          = QColor(obj.value("bad").toString());
    arg_theme.badFill      = QColor(obj.value("bad_fill").toString());
    arg_theme.danger       = QColor(obj.value("danger").toString());
    arg_theme.dangerFill   = QColor(obj.value("danger_fill").toString());
    arg_theme.font.fromString(obj.value("font").toString());
    arg_theme.outerRadiusPx = obj.value("outer_radius_px").toInt();
    arg_theme.innerRadiusPx = obj.value("inner_radius_px").toInt();
    arg_theme.borderWidthPx = obj.value("border_width_px").toInt();
    arg_theme.fieldHeightPx = obj.value("field_height_px").toInt();

    jsonFile.close();
    qCDebug(THEME) << "Loaded theme: " << themeName;

    return true;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
QDir JsonThemeHandler::mf_checkThemeFolderExistance()
{
    QDir themesDir(QCoreApplication::applicationDirPath() + "/themes");

    //Ensure themes dir exists
    if(!themesDir.exists())
    {
        themesDir.mkpath(".");
        qCDebug(FS) << "Created themes directory at:" << themesDir.absolutePath();
    }

    return themesDir;
}
