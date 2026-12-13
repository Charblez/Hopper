//---------------------------------------------------------------------------
// Filename: VersionUtils.h
// Author: Charles Bassani
// Description: Helpers for comparing and classifying mc version strings
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QList>
#include <QString>
#include <QStringList>
#include <algorithm>

#include "../version/VersionInfo.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace VersionUtils
{
    //Numeric components of a version's core: "1.20.4-pre1" -> {1, 20, 4}.
    //Empty when the core isn't dotted numbers.
    inline QList<int> numericParts(const QString& arg_version)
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

    //Plain dotted releases only: "1.21.4", "26.1"
    inline bool isRelease(const QString& arg_version)
    {
        return !arg_version.contains('-') && !numericParts(arg_version).isEmpty();
    }

    //Pre-releases and release candidates count as snapshots
    inline VersionInfo::eReleaseTypes guessReleaseType(const QString& arg_version)
    {
        return isRelease(arg_version) ? VersionInfo::RELEASE : VersionInfo::SNAPSHOT;
    }

    //Compares numeric cores, padding missing parts with zero.
    //Returns <0, 0, >0. Unparseable versions sort before parseable ones.
    inline int compare(const QString& arg_left, const QString& arg_right)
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

    inline bool isAtLeast(const QString& arg_version, const QString& arg_minimum)
    {
        return !numericParts(arg_version).isEmpty() && compare(arg_version, arg_minimum) >= 0;
    }

    //Sorts newest first, keeping input order for equal cores
    inline void sortNewestFirst(QStringList& arg_versions)
    {
        std::stable_sort(arg_versions.begin(), arg_versions.end(),
                         [](const QString& arg_left, const QString& arg_right)
                         { return compare(arg_left, arg_right) > 0; });
    }
}
