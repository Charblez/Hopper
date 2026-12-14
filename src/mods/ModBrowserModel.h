//---------------------------------------------------------------------------
// Filename: ModBrowserModel.h
// Author: Charles Bassani
// Description: Paginated Modrinth or CurseForge search results for the mod
//              browser, with categories to filter by
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QAbstractListModel>
#include <QJsonObject>
#include <QList>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include "../network/NetworkTicket.h"
#include "../server/Server.h"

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
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ModBrowserModel(QObject* argp_parent = nullptr);
    ~ModBrowserModel() override;

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE void search();
    Q_INVOKABLE void loadMore();
    Q_INVOKABLE void clear();
    Q_INVOKABLE QVariantMap projectAt(int arg_row) const;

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
    // Private Types
    //-----------------------------------------------------------------------
    struct ModHit
    {
        QString projectId;
        QString slug;
        QString title;
        QString description;
        QString author;
        QString iconUrl;
        qint64 downloads = 0;
        QString categories;
        QString source;
        QString websiteUrl;
        bool downloadable = true;   //False when a CurseForge author blocks third-party downloads
    };

    //-----------------------------------------------------------------------
    // Private Constants
    //-----------------------------------------------------------------------
    static constexpr int PAGE_SIZE = 20;
    static constexpr int SEARCH_RETRIES = 3;

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_fetch(int arg_offset, int arg_generation);
    QString mf_modrinthSearchUrl(int arg_offset) const;
    QString mf_curseForgeSearchUrl(int arg_offset) const;
    void mf_handleReply(const QByteArray& arg_data, int arg_offset, const QString& arg_source);
    void mf_applyHits(const QList<ModHit>& arg_parsed, int arg_offset);
    void mf_fetchModrinthDetails(const QString& arg_key);
    void mf_fetchCurseForgeDetails(const QString& arg_key);
    void mf_handleProjectDetailsReply(const QByteArray& arg_data, const QString& arg_projectIdOrSlug);
    void mf_handleCategoriesReply(const QByteArray& arg_data, const QString& arg_projectType);
    void mf_handleCurseForgeCategoriesReply(const QByteArray& arg_data);
    void mf_resetCategories();
    QString mf_projectType() const;
    QString mf_categoriesKey() const;
    QString mf_sourceLabel() const;
    bool mf_isCurseForge() const;
    void mf_setLoading(bool arg_loading);
    void mf_cancelRequests();
    QVariant mf_valueFor(const ModHit& arg_hit, int arg_role) const;
    QVariantMap mf_mapFor(const ModHit& arg_hit) const;

    //"game-mechanics" -> "Game mechanics"
    static QString mf_displayName(const QString& arg_name);

    static ModHit mf_curseForgeHit(const QJsonObject& arg_mod);
    static QString mf_modrinthUrl(const QString& arg_projectType, const QString& arg_slugOrId);

    //Tag SVGs use currentColor, which renders black; white keeps them tintable
    static QString mf_iconDataUrl(const QString& arg_svg);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<Server> mp_server;
    QString m_searchText;
    QList<ModHit> m_hits;
    QPointer<NetworkTicket> mp_searchTicket;
    QPointer<NetworkTicket> mp_detailTicket;
    QPointer<NetworkTicket> mp_categoriesTicket;
    QVariantList m_categories;
    QString m_categoriesType;
    QStringList m_selectedCategories;
    bool m_categoriesLoading = false;
    bool m_loading = false;
    int m_offset = 0;
    int m_totalHits = 0;
    int m_searchGeneration = 0;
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
