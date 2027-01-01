//---------------------------------------------------------------------------
// Filename: VersionManifestManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "VersionManifestManager.h"
//---------------------------------------------------------------------------

#include "src/core/Logging.h"
#include "src/flavor/FlavorManifestHandler_Base.h"
#include "src/flavor/FlavorRegistry.h"
#include "src/network/NetworkConnectionManager.h"

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
VersionManifestManager &VersionManifestManager::instance()
{
    static VersionManifestManager instance;
    return instance;
}

//-----------------------------------------------------------------------
// Invokable Functions
//-----------------------------------------------------------------------
void VersionManifestManager::selectVersionList(FlavorInfo::eFlavors arg_flavor)
{
    if(arg_flavor == m_activeFlavor) return;
    m_activeFlavor = arg_flavor;
    m_versionListModel.selectVersionList(arg_flavor);
}

void VersionManifestManager::updateManifests()
{
    if(NetworkConnectionManager::instance().connectionState() == NetworkConnectionManager::eNetworkConnectionState::ONLINE)
    {
        mf_fetchManifests();
    }
    else
    {
        emit manifestsFetchFailed("Hopper not online");
    }
}

void VersionManifestManager::selectSecondaries(FlavorInfo::eFlavors arg_flavor, const QString& arg_version)
{
    const QString key = mf_secondariesKey(arg_flavor, arg_version);
    if(key == m_secondariesKey) return;

    m_secondariesKey = key;
    m_secondariesError.clear();

    FlavorManifestHandler_Base* p_handler = m_handlers.value(arg_flavor);
    if(arg_version.isEmpty() || !p_handler || FlavorInfo{arg_flavor}.secondaryName().isEmpty())
    {
        m_secondaries.clear();
        m_secondariesLoading = false;
    }
    else if(m_secondariesCache.contains(key))
    {
        m_secondariesOrder.removeOne(key);
        m_secondariesOrder.append(key);
        m_secondaries = m_secondariesCache.value(key);
        m_secondariesLoading = false;
    }
    else
    {
        m_secondaries.clear();
        m_secondariesLoading = true;
        p_handler->fetchSecondaries(arg_version);
    }

    emit secondariesChanged();
}

//-----------------------------------------------------------------------
// Public Functions
//-----------------------------------------------------------------------
void VersionManifestManager::loadCachedVersions()
{
    m_versionListModel.selectVersionList(m_activeFlavor);
}

void VersionManifestManager::init()
{
    if(NetworkConnectionManager::instance().connectionState() != NetworkConnectionManager::eNetworkConnectionState::ONLINE)
    {
        QObject::connect(&NetworkConnectionManager::instance(), &NetworkConnectionManager::appOnline, this, [this](){
            mf_fetchManifests();
        }, Qt::SingleShotConnection);
    }
    else
    {
        mf_fetchManifests();
    }
}

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
VersionManifestManager::VersionManifestManager(QObject *argp_parent)
    : QObject(argp_parent), m_versionListModel(this)
{
    for(FlavorInfo::eFlavors flavor : FlavorRegistry::flavors())
    {
        FlavorManifestHandler_Base* p_handler = FlavorRegistry::createManifestHandler(flavor, this);
        m_handlers.insert(flavor, p_handler);

        QObject::connect(p_handler, &FlavorManifestHandler_Base::manifestUpdated, this, [this, flavor]()
        {
            if(flavor == m_activeFlavor) m_versionListModel.selectVersionList(flavor);
            mf_onManifestSettled();
        });

        QObject::connect(p_handler, &FlavorManifestHandler_Base::manifestUpdateFailed, this,
                         [this, p_handler](const QString& arg_reason)
        {
            m_failedManifests.append(p_handler->flavorName() + ": " + arg_reason);
            mf_onManifestSettled();
        });

        QObject::connect(p_handler, &FlavorManifestHandler_Base::secondariesFetched, this,
                         [this, flavor](const QString& arg_version, const QStringList& arg_secondaries)
        {
            const QString key = mf_secondariesKey(flavor, arg_version);
            m_secondariesCache.insert(key, arg_secondaries);
            m_secondariesOrder.removeOne(key);
            m_secondariesOrder.append(key);
            while(m_secondariesOrder.size() > MAX_SECONDARIES_CACHE)
                m_secondariesCache.remove(m_secondariesOrder.takeFirst());
            if(key != m_secondariesKey) return;

            m_secondaries = arg_secondaries;
            m_secondariesLoading = false;
            emit secondariesChanged();
        });

        QObject::connect(p_handler, &FlavorManifestHandler_Base::secondariesFetchFailed, this,
                         [this, flavor](const QString& arg_version, const QString& arg_reason)
        {
            if(mf_secondariesKey(flavor, arg_version) != m_secondariesKey) return;

            m_secondaries.clear();
            m_secondariesLoading = false;
            m_secondariesError = arg_reason;
            emit secondariesChanged();
        });
    }
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void VersionManifestManager::mf_fetchManifests()
{
    if(m_pendingManifests > 0) return;

    m_failedManifests.clear();
    m_pendingManifests = m_handlers.size();
    for(FlavorManifestHandler_Base* p_handler : std::as_const(m_handlers)) p_handler->updateManifest();
}

void VersionManifestManager::mf_onManifestSettled()
{
    if(m_pendingManifests == 0 || --m_pendingManifests > 0) return;

    if(m_failedManifests.isEmpty())
    {
        emit manifestsFetched();
        return;
    }

    //One flavor's API being down shouldn't hide the others
    qCWarning(NETWORK) << "Some manifests failed to update:" << m_failedManifests;
    emit manifestsFetchFailed(m_failedManifests.join('\n'));
}

QString VersionManifestManager::mf_secondariesKey(FlavorInfo::eFlavors arg_flavor, const QString& arg_version) const
{
    return QString::number(arg_flavor) + '/' + arg_version;
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
VersionListModel* VersionManifestManager::versionListModel() { return &m_versionListModel; }

QVariantList VersionManifestManager::flavors() const
{
    QVariantList flavors;
    for(FlavorInfo::eFlavors flavor : FlavorRegistry::flavors())
        flavors.append(QVariant::fromValue(FlavorInfo{flavor}));
    return flavors;
}

QStringList VersionManifestManager::secondaries() const { return m_secondaries; }
bool VersionManifestManager::secondariesLoading() const { return m_secondariesLoading; }
QString VersionManifestManager::secondariesError() const { return m_secondariesError; }
