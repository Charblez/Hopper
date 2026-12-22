//---------------------------------------------------------------------------
// Filename: PlayerIdentity.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerIdentity.h"
//---------------------------------------------------------------------------

#include <QRegularExpression>
#include <QUuid>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QString PlayerIdentity::normalizedUuid(const QString& arg_uuid)
{
    static const QRegularExpression k_uuidRegex(QStringLiteral("^[0-9a-f]{32}$"));
    QString uuid = arg_uuid.trimmed().toLower();
    uuid.remove('-');
    return k_uuidRegex.match(uuid).hasMatch() ? uuid : QString();
}

QString PlayerIdentity::dashedUuid(const QString& arg_uuid)
{
    const QString uuid = normalizedUuid(arg_uuid);
    if(uuid.isEmpty()) return {};
    return QUuid::fromRfc4122(QByteArray::fromHex(uuid.toLatin1())).toString(QUuid::WithoutBraces);
}

bool PlayerIdentity::isMojangAccount(const QString& arg_uuid)
{
    const QString uuid = normalizedUuid(arg_uuid);
    return !uuid.isEmpty() && uuid[12] == '4';
}

bool PlayerIdentity::isCommandSafe(const QString& arg_name)
{
    static const QRegularExpression k_nameRegex(QStringLiteral(R"(\A[.+*]?[A-Za-z0-9_]{1,32}\z)"));
    return k_nameRegex.match(arg_name).hasMatch();
}
