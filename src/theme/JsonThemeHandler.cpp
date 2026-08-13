//---------------------------------------------------------------------------
// Filename: JsonThemeHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "JsonThemeHandler.h"
//---------------------------------------------------------------------------

#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

#include "src/core/Logging.h"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
QStringList JsonThemeHandler::getThemes()
{
    //Return json files in directory
    QDir themesDir(themeFilePath(""));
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

bool JsonThemeHandler::loadTheme(Theme &arg_theme, const QString &arg_themeName, QString* argp_msg)
{
    //Ensure files
    mf_ensureThemesDir();

    //Check if file exists
    QString themeName = arg_themeName.trimmed() + ".json";
    QFile jsonFile(themeFilePath(themeName));

    if(!jsonFile.open(QIODevice::ReadOnly))
    {
        jsonFile.close();
        if(argp_msg) *argp_msg = "Couldn't Open Theme";
        qCCritical(FS).noquote() << "Couldn't open" << themeName << "for reading";
        return false;
    }

    QJsonDocument doc = QJsonDocument::fromJson(jsonFile.readAll());
    jsonFile.close();


    if(doc.isEmpty())
    {
        if(argp_msg) *argp_msg = "Theme Empty";
        qCCritical(FS).noquote() << themeName << "contained an empty document";
        return false;
    }

    if(!doc.isObject())
    {
        if(argp_msg) *argp_msg = "Theme Corrupted";
        qCCritical(FS).noquote() << themeName << "root is not an object";
        return false;
    }

    QJsonObject obj = doc.object();

    //Check to make sure all values are present
    QStringList requiredKeys = {
        "name", "contrast", "contrast_dull", "highlight", "primary0", "primary1",
        "primary2", "primary_fill", "surface0", "surface1", "surface2", "surface3", "good",
        "good_fill", "warning", "warning_fill", "bad", "bad_fill", "danger",
        "danger_fill", "font", "outer_radius_px", "inner_radius_px",
        "border_width_px", "field_height_px", "transition_time", "content_spacing_px"
    };

    for(const QString &key : requiredKeys)
    {
        if(!obj.contains(key) || obj.value(key).isNull())
        {
            if(argp_msg) *argp_msg = "Config Corrupted";
            qCWarning(FS).noquote() << themeName << " invalid: Missing key -> " << key;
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
    arg_theme.surface3     = QColor(obj.value("surface3").toString());
    arg_theme.good         = QColor(obj.value("good").toString());
    arg_theme.goodFill     = QColor(obj.value("good_fill").toString());
    arg_theme.warning      = QColor(obj.value("warning").toString());
    arg_theme.warningFill  = QColor(obj.value("warning_fill").toString());
    arg_theme.bad          = QColor(obj.value("bad").toString());
    arg_theme.badFill      = QColor(obj.value("bad_fill").toString());
    arg_theme.danger       = QColor(obj.value("danger").toString());
    arg_theme.dangerFill   = QColor(obj.value("danger_fill").toString());
    arg_theme.font         = obj.value("font").toString();
    arg_theme.outerRadiusPx = obj.value("outer_radius_px").toInt();
    arg_theme.innerRadiusPx = obj.value("inner_radius_px").toInt();
    arg_theme.borderWidthPx = obj.value("border_width_px").toInt();
    arg_theme.fieldHeightPx = obj.value("field_height_px").toInt();
    arg_theme.transitionTime = obj.value("transition_time").toInt();
    arg_theme.contentSpacingPx = obj.value("content_spacing_px").toInt();

    qCDebug(FS).noquote() << "Loaded" << themeName;
    return true;
}

bool JsonThemeHandler::saveTheme(Theme &arg_theme, QString* argp_msg)
{
    //Ensure files
    mf_ensureThemesDir();

    //Empty string check
    QString themeName = arg_theme.name.trimmed();

    if(themeName.isEmpty())
    {
        if(argp_msg) *argp_msg = "Theme Name Empty";
        qCWarning(THEME) << "Theme name empty. Cannot save";
        return false;
    }

    //Add json extension
    themeName += ".json";

    QFile jsonFile(themeFilePath(themeName));
    if(!jsonFile.open(QIODevice::WriteOnly))
    {
        if(argp_msg) *argp_msg = "Couldn't Open Theme";
        qCCritical(THEME).noquote() << "Cannot open " << themeName << "for writing";
        return false;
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
    obj.insert("surface3", arg_theme.surface3.name(QColor::HexArgb));
    obj.insert("good", arg_theme.good.name(QColor::HexArgb));
    obj.insert("good_fill", arg_theme.goodFill.name(QColor::HexArgb));
    obj.insert("warning", arg_theme.warning.name(QColor::HexArgb));
    obj.insert("warning_fill", arg_theme.warningFill.name(QColor::HexArgb));
    obj.insert("bad", arg_theme.bad.name(QColor::HexArgb));
    obj.insert("bad_fill", arg_theme.badFill.name(QColor::HexArgb));
    obj.insert("danger", arg_theme.danger.name(QColor::HexArgb));
    obj.insert("danger_fill", arg_theme.dangerFill.name(QColor::HexArgb));
    obj.insert("font", arg_theme.font);
    obj.insert("outer_radius_px", arg_theme.outerRadiusPx);
    obj.insert("inner_radius_px", arg_theme.innerRadiusPx);
    obj.insert("border_width_px", arg_theme.borderWidthPx);
    obj.insert("field_height_px", arg_theme.fieldHeightPx);
    obj.insert("transition_time", arg_theme.transitionTime);
    obj.insert("content_spacing_px", arg_theme.contentSpacingPx);

    doc.setObject(obj);

    if(!jsonFile.write(doc.toJson()))
    {
        jsonFile.close();
        if(argp_msg) *argp_msg = "Couldn't Save Theme";
        qCCritical(FS).noquote() << "Couldn't write theme data to" << themeName;
        return false;
    }

    jsonFile.close();
    qCDebug(FS).noquote() << "Wrote theme data to" << themeName;
    return true;
}

QString JsonThemeHandler::themeFilePath(const QString &arg_themeName)
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    return QDir::cleanPath(base + "/themes/" + arg_themeName);
}

void JsonThemeHandler::mf_ensureThemesDir()
{
    QDir baseDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
    QDir themesDir(baseDir.filePath("themes"));

    if(!themesDir.exists())
    {
        themesDir.mkpath(".");
        qCWarning(CORE) << "Themes dir missing. Recreated";
    }
}