//---------------------------------------------------------------------------
// Filename: ModBrowserModel.h
// Author: Charles Bassani
// Description: Paginated Modrinth or CurseForge search results for the mod
//              browser, with categories to filter by
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QAbstractListModel>
#include <QList>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include "ModHit.h"
#include "../server/Server.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class ModCategoryLoader;
class ModDetailsLoader;
class ModSearchLoader;
struct ModSearchQuery;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ModBrowserModel : public QAbstractListModel
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(Server* server READ server WRITE setServer NOTIFY serverChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(bool hasMore READ hasMore NOTIFY statsChanged)
    Q_PROPERTY(int totalHits READ totalHits NOTIFY statsChanged)
    Q_PROPERTY(QVariantList categories READ categories NOTIFY categoriesChanged)
    Q_PROPERTY(bool categoriesLoading READ categoriesLoading NOTIFY categoriesChanged)
    Q_PROPERTY(QStringList selectedCategories READ selectedCategories WRITE setSelectedCategories NOTIFY selectedCategoriesChanged)
    Q_PROPERTY(QString source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(bool modpacks READ modpacks WRITE setModpacks NOTIFY modpacksChanged)
    Q_PROPERTY(bool serverSideOnly READ serverSideOnly WRITE setServerSideOnly NOTIFY serverSideOnlyChanged)

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum Roles
    {
        PROJECT_ID_ROLE = Qt::UserRole + 1,
        SLUG_ROLE,
        TITLE_ROLE,
        DESCRIPTION_ROLE,
        AUTHOR_ROLE,
        ICON_URL_ROLE,
        DOWNLOADS_ROLE,
        CATEGORIES_ROLE,
        SOURCE_ROLE,
        WEBSITE_URL_ROLE,
        DOWNLOADABLE_ROLE
    };

    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    static constexpr int MAX_HITS = 500;

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ModBrowserModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE void search();
    Q_INVOKABLE void loadMore();
    Q_INVOKABLE void clear();
    Q_INVOKABLE QVariantMap projectAt(int arg_row) const;
    Q_INVOKABLE QString projectIdAt(int arg_row) const;

    //Full project page, answered through projectDetailsReady; an empty
    //source uses the browser's current one
    Q_INVOKABLE void fetchProjectDetails(const QString& arg_projectIdOrSlug,
                                         const QString& arg_source = QString());

    //Categories for the searched source and project type, fetched once each
    Q_INVOKABLE void fetchCategories();
    Q_INVOKABLE void toggleCategory(const QString& arg_name);
    Q_INVOKABLE void clearCategories();
    Q_INVOKABLE QString categoryDisplayName(const QString& arg_name) const;

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    int rowCount(const QModelIndex& arg_index = QModelIndex()) const override;
    QVariant data(const QModelIndex& arg_index, int arg_role) const override;
    QHash<int, QByteArray> roleNames() const override;
    QString modrinthSearchUrl(int arg_offset = 0) const;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    Server* server() const;
    QString searchText() const;
    bool loading() const;
    bool hasMore() const;
    int totalHits() const;
    QVariantList categories() const;
    bool categoriesLoading() const;
    QStringList selectedCategories() const;
    QString source() const;
    bool modpacks() const;
    bool serverSideOnly() const;

    void setServer(Server* argp_server);
    void setSearchText(const QString& arg_text);
    void setSelectedCategories(const QStringList& arg_names);

    //"modrinth" or "curseforge"; switching clears results and filters
    void setSource(const QString& arg_source);
    void setModpacks(bool arg_modpacks);
    void setServerSideOnly(bool arg_serverSideOnly);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    ModSearchQuery mf_query(int arg_offset) const;
    void mf_applyHits(const QList<ModHit>& arg_parsed, int arg_offset);
    void mf_resetCategories();
    QVariant mf_valueFor(const ModHit& arg_hit, int arg_role) const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<Server> mp_server;
    QString m_searchText;
    QList<ModHit> m_hits;
    ModCategoryLoader* mp_categories = nullptr;
    ModDetailsLoader* mp_details = nullptr;
    ModSearchLoader* mp_search = nullptr;
    QStringList m_selectedCategories;
    int m_totalHits = 0;
    QString m_source = QStringLiteral("modrinth");
    bool m_modpacks = false;
    bool m_serverSideOnly = true;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void serverChanged();
    void searchTextChanged();
    void loadingChanged();
    void statsChanged();
    void categoriesChanged();
    void selectedCategoriesChanged();
    void sourceChanged();
    void modpacksChanged();
    void serverSideOnlyChanged();
    void projectDetailsReady(const QString& arg_projectIdOrSlug, const QVariantMap& arg_details);
    void errorOccurred(const QString& arg_message);
};
