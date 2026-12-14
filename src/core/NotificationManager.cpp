//---------------------------------------------------------------------------
// Filename: NotificationManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NotificationManager.h"

#include <QPointer>
#include <QTimer>
//---------------------------------------------------------------------------

NotificationManager& NotificationManager::instance()
{
    static NotificationManager instance;
    return instance;
}

NotificationManager::NotificationManager(QObject* argp_parent)
    : QAbstractListModel(argp_parent) {}

int NotificationManager::show(const QString& arg_message,
                              const QString& arg_kind,
                              int arg_durationMs)
{
    const QString trimmed = arg_message.trimmed();
    if(trimmed.isEmpty()) return 0;

    //Keep the overlay tidy by dropping the oldest toast if full
    if(m_toasts.size() >= MAX_VISIBLE)
    {
        beginRemoveRows(QModelIndex(), 0, 0);
        m_toasts.removeFirst();
        endRemoveRows();
    }

    const int id = m_nextId++;
    const int row = m_toasts.size();
    beginInsertRows(QModelIndex(), row, row);
    m_toasts.append({id, trimmed, arg_kind});
    endInsertRows();

    if(arg_durationMs > 0)
    {
        QPointer<NotificationManager> guard(this);
        QTimer::singleShot(arg_durationMs, this, [guard, id]() {
            if(guard) guard->dismiss(id);
        });
    }

    return id;
}

void NotificationManager::dismiss(int arg_id)
{
    for(int i = 0; i < m_toasts.size(); ++i)
    {
        if(m_toasts[i].id == arg_id)
        {
            beginRemoveRows(QModelIndex(), i, i);
            m_toasts.removeAt(i);
            endRemoveRows();
            return;
        }
    }
}

void NotificationManager::clear()
{
    if(m_toasts.isEmpty()) return;
    beginResetModel();
    m_toasts.clear();
    endResetModel();
}

int NotificationManager::rowCount(const QModelIndex& arg_parent) const
{
    return arg_parent.isValid() ? 0 : m_toasts.size();
}

QVariant NotificationManager::data(const QModelIndex& arg_index, int arg_role) const
{
    if(!arg_index.isValid() || arg_index.row() < 0 || arg_index.row() >= m_toasts.size())
        return {};

    const Toast& toast = m_toasts[arg_index.row()];
    switch(arg_role)
    {
        case ID_ROLE:      return toast.id;
        case MESSAGE_ROLE: return toast.message;
        case KIND_ROLE:    return toast.kind;
        default:           return {};
    }
}

QHash<int, QByteArray> NotificationManager::roleNames() const
{
    return {
        {ID_ROLE,      "toastId"},
        {MESSAGE_ROLE, "message"},
        {KIND_ROLE,    "kind"}
    };
}
