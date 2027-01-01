//---------------------------------------------------------------------------
// Filename: GameInstanceListModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "GameInstanceListModel.h"
//---------------------------------------------------------------------------

#include <memory>

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
GameInstanceListModel::GameInstanceListModel(QObject *argp_parent)
    : QAbstractListModel(argp_parent) {}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
GameInstance *GameInstanceListModel::getInstance(const QString &arg_id)
{
    return m_instanceLUT.value(arg_id);
}

bool GameInstanceListModel::containsName(const QString &arg_name)
{
    return m_names.contains(arg_name.toLower());
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
int GameInstanceListModel::rowCount(const QModelIndex &arg_index) const
{
    if(arg_index.isValid()) return 0;
    return m_instances.size();
}

QVariant GameInstanceListModel::data(const QModelIndex &arg_index, int arg_role) const
{
    if(!arg_index.isValid()) return QVariant();

    int row = arg_index.row();
    if(row < 0 || row >= m_instances.size()) return QVariant();

    GameInstance* p_instance = m_instances.at(row);
    if(!p_instance) return QVariant();

    switch(arg_role)
    {
        case MODEL_DATA_ROLE:
            return QVariant::fromValue(p_instance);
        default:
            return QVariant();
    }
}

QHash<int, QByteArray> GameInstanceListModel::roleNames() const
{
    return {{MODEL_DATA_ROLE, "modelData"}};
}

void GameInstanceListModel::setInstances(const QList<GameInstance*>& arg_instances)
{
    beginResetModel();

    qDeleteAll(m_instances);
    m_instanceLUT.clear();
    m_names.clear();

    m_instances = arg_instances;
    m_instances.removeAll(nullptr);
    for(GameInstance* p_instance : std::as_const(m_instances))
    {
        m_instanceLUT.insert(p_instance->id(), p_instance);
        m_names.insert(p_instance->name().toLower());
        mf_connectSignals(p_instance);
    }

    endResetModel();
}

void GameInstanceListModel::addInstance(GameInstance *argp_instance)
{
    if(!argp_instance) return;

    int index = m_instances.size();
    beginInsertRows(QModelIndex(), index, index);

    m_instances.append(argp_instance);
    m_instanceLUT.insert(argp_instance->id(), argp_instance);
    m_names.insert(argp_instance->name().toLower());
    mf_connectSignals(argp_instance);

    endInsertRows();
}

void GameInstanceListModel::removeInstance(const QString &arg_id)
{
    if(!m_instanceLUT.value(arg_id)) return;

    GameInstance* p_instance = m_instanceLUT.value(arg_id);
    int row = m_instances.indexOf(p_instance);

    if(row == -1) return;

    beginRemoveRows(QModelIndex(), row, row);

    m_instances.removeAt(row);
    m_instanceLUT.remove(arg_id);
    m_names.remove(p_instance->name().toLower());

    endRemoveRows();
}

void GameInstanceListModel::mf_connectSignals(GameInstance *argp_instance)
{
    const auto previousName = std::make_shared<QString>(argp_instance->name().toLower());
    QObject::connect(argp_instance, &GameInstance::nameChanged,
                     this, [this, argp_instance, previousName]() {
        m_names.remove(*previousName);
        *previousName = argp_instance->name().toLower();
        m_names.insert(*previousName);
        mf_dataChanged(argp_instance);
    });

    for(const auto signal : {&GameInstance::createdAtChanged, &GameInstance::versionInfoChanged,
                             &GameInstance::flavorInfoChanged, &GameInstance::statusChanged,
                             &GameInstance::favoritedChanged, &GameInstance::hasIconChanged,
                             &GameInstance::iconChanged})
    {
        QObject::connect(argp_instance, signal,
                         this, [this, argp_instance](){ mf_dataChanged(argp_instance); });
    }
}

void GameInstanceListModel::mf_dataChanged(GameInstance *argp_instance)
{
    const int row = m_instances.indexOf(argp_instance);

    if(row < 0) return;

    const QModelIndex modelIndex = index(row, 0);

    emit dataChanged(modelIndex, modelIndex, { MODEL_DATA_ROLE });
}
