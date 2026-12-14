//---------------------------------------------------------------------------
// Filename: NotificationManager.h
// Author: Charles Bassani
// Description: App-wide transient overlay toast notification model
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QAbstractListModel>
#include <QList>
#include <QString>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class NotificationManager : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Roles
    {
        ID_ROLE = Qt::UserRole + 1,
        MESSAGE_ROLE,
        KIND_ROLE
    };

    NotificationManager(const NotificationManager&) = delete;
    NotificationManager(NotificationManager&&) = delete;
    NotificationManager& operator=(const NotificationManager&) = delete;
    NotificationManager& operator=(NotificationManager&&) = delete;
    static NotificationManager& instance();

    Q_INVOKABLE int show(const QString& arg_message,
                         const QString& arg_kind = QStringLiteral("info"),
                         int arg_durationMs = 4200);
    Q_INVOKABLE void dismiss(int arg_id);
    Q_INVOKABLE void clear();

    int rowCount(const QModelIndex& arg_parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& arg_index, int arg_role) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    explicit NotificationManager(QObject* argp_parent = nullptr);

    struct Toast
    {
        int id = 0;
        QString message;
        QString kind;
    };

    static constexpr int MAX_VISIBLE = 4;

    QList<Toast> m_toasts;
    int m_nextId = 1;
};
