//---------------------------------------------------------------------------
// Filename: VersionUtils.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "VersionUtils.h"
//---------------------------------------------------------------------------

#include <algorithm>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QList<int> VersionUtils::numericParts(const QString& arg_version)
{
    QList<int> parts;
    const QString core = arg_version.section('-', 0, 0);
    for(const QString& token : core.split('.'))
    {
        bool ok = false;
        const int value = token.toInt(&ok);
        if(!ok) return {};
        parts.append(value);
    }
    return parts;
}

bool VersionUtils::isRelease(const QString& arg_version)
{
    return !arg_version.contains('-') && !numericParts(arg_version).isEmpty();
}

VersionInfo::eReleaseTypes VersionUtils::guessReleaseType(const QString& arg_version)
{
    return isRelease(arg_version) ? VersionInfo::RELEASE : VersionInfo::SNAPSHOT;
}

int VersionUtils::compare(const QString& arg_left, const QString& arg_right)
{
    const QList<int> left = numericParts(arg_left);
    const QList<int> right = numericParts(arg_right);
    if(left.isEmpty() || right.isEmpty()) return int(!left.isEmpty()) - int(!right.isEmpty());

    const qsizetype count = std::max(left.size(), right.size());
    for(qsizetype i = 0; i < count; ++i)
    {
        const int difference = left.value(i) - right.value(i);
        if(difference != 0) return difference;
    }
    return 0;
}

bool VersionUtils::isAtLeast(const QString& arg_version, const QString& arg_minimum)
{
    return !numericParts(arg_version).isEmpty() && compare(arg_version, arg_minimum) >= 0;
}

void VersionUtils::sortNewestFirst(QStringList& arg_versions)
{
    std::stable_sort(arg_versions.begin(), arg_versions.end(),
                     [](const QString& arg_left, const QString& arg_right)
                     { return compare(arg_left, arg_right) > 0; });
}
