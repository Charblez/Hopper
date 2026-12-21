//---------------------------------------------------------------------------
// Filename: ModBrowserReplies.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModBrowserReplies.h"
//---------------------------------------------------------------------------

#include <algorithm>
#include <utility>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QStringList>

#include "CurseForgeApi.h"
#include "ModrinthApi.h"
#include "ModSource.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    //Tag SVGs use currentColor, which renders black; white keeps them tintable
    QString mf_iconDataUrl(const QString& arg_svg)
    {
        if(arg_svg.trimmed().isEmpty()) return {};

        QString svg = arg_svg;
        svg.replace("currentColor", "#FFFFFF");
        return QStringLiteral("data:image/svg+xml;base64,") + QString::fromLatin1(svg.toUtf8().toBase64());
    }

    ModSearchPage mf_curseForgePage(const QJsonObject& arg_reply)
    {
        ModSearchPage page;
        const QJsonArray mods = arg_reply.value("data").toArray();
        const int totalCount = arg_reply.value("pagination").toObject().value("totalCount").toInt();

        //CurseForge can't page past its result window
        page.totalHits = qMin(totalCount, CurseForgeApi::MAX_RESULT_WINDOW);

        page.hits.reserve(mods.size());
        for(const QJsonValue& value : mods)
        {
            const ModHit hit = ModBrowserReplies::curseForgeHit(value.toObject());
            if(!hit.projectId.isEmpty()) page.hits.append(hit);
        }
        return page;
    }

    ModSearchPage mf_modrinthPage(const QJsonObject& arg_reply)
    {
        ModSearchPage page;
        const QJsonArray hits = arg_reply.value("hits").toArray();
        page.totalHits = arg_reply.value("total_hits").toInt();

        page.hits.reserve(hits.size());
        for(const QJsonValue& value : hits)
        {
            const QJsonObject hitObject = value.toObject();
            ModHit hit;
            hit.projectId = hitObject.value("project_id").toString();
            hit.slug = hitObject.value("slug").toString();
            hit.title = hitObject.value("title").toString();
            hit.description = hitObject.value("description").toString();
            hit.author = hitObject.value("author").toString();
            hit.iconUrl = hitObject.value("icon_url").toString();
            hit.downloads = static_cast<qint64>(hitObject.value("downloads").toDouble());
            hit.source = QString::fromLatin1(ModrinthApi::SOURCE_NAME);
            hit.websiteUrl = ModrinthApi::projectUrl(hitObject.value("project_type").toString(),
                                                     hit.slug.isEmpty() ? hit.projectId : hit.slug);

            QStringList categories;
            for(const QJsonValue& category : hitObject.value("display_categories").toArray())
                categories << ModBrowserReplies::displayName(category.toString());
            hit.categories = categories.join(", ");

            if(!hit.projectId.isEmpty()) page.hits.append(hit);
        }
        return page;
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
ModSearchPage ModBrowserReplies::searchPage(const QByteArray& arg_data, const QString& arg_source, bool* argp_ok)
{
    QJsonParseError jsonError;
    const QJsonDocument doc = QJsonDocument::fromJson(arg_data, &jsonError);
    *argp_ok = jsonError.error == QJsonParseError::NoError && doc.isObject();
    if(!*argp_ok) return {};

    return ModSource::isCurseForge(arg_source) ? mf_curseForgePage(doc.object()) : mf_modrinthPage(doc.object());
}

ModHit ModBrowserReplies::curseForgeHit(const QJsonObject& arg_mod)
{
    ModHit hit;
    hit.projectId = CurseForgeApi::idString(arg_mod.value("id"));
    hit.slug = arg_mod.value("slug").toString();
    hit.title = arg_mod.value("name").toString();
    hit.description = arg_mod.value("summary").toString();
    hit.iconUrl = arg_mod.value("logo").toObject().value("thumbnailUrl").toString();
    hit.downloads = static_cast<qint64>(arg_mod.value("downloadCount").toDouble());
    hit.source = QString::fromLatin1(CurseForgeApi::SOURCE_NAME);
    hit.websiteUrl = CurseForgeApi::projectUrl(arg_mod);

    //Null means the author never chose, which CurseForge treats as allowed
    const QJsonValue distribution = arg_mod.value("allowModDistribution");
    hit.downloadable = !distribution.isBool() || distribution.toBool();

    const QJsonArray authors = arg_mod.value("authors").toArray();
    if(!authors.isEmpty()) hit.author = authors.first().toObject().value("name").toString();

    QStringList categories;
    for(const QJsonValue& category : arg_mod.value("categories").toArray())
    {
        const QString name = category.toObject().value("name").toString();
        if(!name.isEmpty() && !categories.contains(name)) categories << name;
    }
    hit.categories = categories.join(", ");

    return hit;
}

QVariantMap ModBrowserReplies::modrinthDetails(const QByteArray& arg_data, bool* argp_ok)
{
    QJsonParseError jsonError;
    const QJsonDocument doc = QJsonDocument::fromJson(arg_data, &jsonError);
    *argp_ok = jsonError.error == QJsonParseError::NoError && doc.isObject();
    if(!*argp_ok) return {};

    const QJsonObject obj = doc.object();
    QVariantMap details;
    details["projectId"] = obj.value("id").toString();
    details["slug"] = obj.value("slug").toString();
    details["title"] = obj.value("title").toString();
    details["description"] = obj.value("description").toString();
    details["body"] = obj.value("body").toString();
    details["iconUrl"] = obj.value("icon_url").toString();
    details["downloads"] = static_cast<qint64>(obj.value("downloads").toDouble());
    details["source"] = QString::fromLatin1(ModrinthApi::SOURCE_NAME);
    details["websiteUrl"] = ModrinthApi::projectUrl(obj.value("project_type").toString(),
                                                    obj.value("slug").toString().isEmpty() ? obj.value("id").toString()
                                                                                           : obj.value("slug").toString());

    QStringList categories;
    for(const QJsonValue& category : obj.value("categories").toArray())
        categories << displayName(category.toString());
    details["categories"] = categories.join(", ");

    return details;
}

QVariantList ModBrowserReplies::modrinthCategories(const QByteArray& arg_data,
                                                   const QString& arg_projectType,
                                                   bool* argp_ok)
{
    QJsonParseError jsonError;
    const QJsonDocument doc = QJsonDocument::fromJson(arg_data, &jsonError);
    *argp_ok = jsonError.error == QJsonParseError::NoError && doc.isArray();
    if(!*argp_ok) return {};

    struct CategoryTag
    {
        QString name;
        QString header;
        QString icon;
    };

    //Plugins share the mod tags on Modrinth, so fall back to those
    const QJsonArray tags = doc.array();
    QList<CategoryTag> matched;
    for(const QString& type : {arg_projectType, QStringLiteral("mod")})
    {
        for(const QJsonValue& value : tags)
        {
            const QJsonObject tagObject = value.toObject();
            if(tagObject.value("project_type").toString() != type) continue;

            CategoryTag tag;
            tag.name = tagObject.value("name").toString();
            tag.header = tagObject.value("header").toString();
            tag.icon = tagObject.value("icon").toString();
            if(!tag.name.isEmpty()) matched.append(tag);
        }

        if(!matched.isEmpty()) break;
    }

    //Grouped by header, alphabetical within each group
    std::stable_sort(matched.begin(), matched.end(), [](const CategoryTag& arg_a, const CategoryTag& arg_b)
    {
        if(arg_a.header != arg_b.header) return arg_a.header < arg_b.header;
        return arg_a.name < arg_b.name;
    });

    QVariantList categories;
    for(const CategoryTag& tag : matched)
    {
        QVariantMap map;
        map["name"] = tag.name;
        map["displayName"] = displayName(tag.name);
        map["header"] = tag.header;
        map["headerName"] = displayName(tag.header);
        map["iconUrl"] = mf_iconDataUrl(tag.icon);
        categories.append(map);
    }

    return categories;
}

QVariantList ModBrowserReplies::curseForgeCategories(const QByteArray& arg_data, bool* argp_ok)
{
    const QJsonArray items = CurseForgeApi::data(arg_data, argp_ok).toArray();
    if(!*argp_ok) return {};

    //Filtered by id; the coloured PNG icons don't tint, so none are shown
    QList<QVariantMap> matched;
    for(const QJsonValue& value : items)
    {
        const QJsonObject category = value.toObject();
        if(category.value("isClass").toBool()) continue;

        const QString id = CurseForgeApi::idString(category.value("id"));
        const QString name = category.value("name").toString();
        if(id.isEmpty() || name.isEmpty()) continue;

        QVariantMap map;
        map["name"] = id;
        map["displayName"] = name;
        map["header"] = QString();
        map["headerName"] = QString();
        map["iconUrl"] = QString();
        matched.append(map);
    }

    std::stable_sort(matched.begin(), matched.end(), [](const QVariantMap& arg_a, const QVariantMap& arg_b)
    {
        return arg_a.value("displayName").toString().compare(arg_b.value("displayName").toString(),
                                                              Qt::CaseInsensitive) < 0;
    });

    QVariantList categories;
    for(const QVariantMap& map : std::as_const(matched)) categories.append(map);

    return categories;
}

QString ModBrowserReplies::displayName(const QString& arg_name)
{
    QString name = arg_name.trimmed();
    name.replace('-', ' ');
    name.replace('_', ' ');
    if(!name.isEmpty()) name[0] = name.at(0).toUpper();
    return name;
}
