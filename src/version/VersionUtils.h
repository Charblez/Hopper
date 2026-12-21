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

#include "../version/VersionInfo.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace VersionUtils
{
    //Numeric components of a version's core: "1.20.4-pre1" -> {1, 20, 4}.
    //Empty when the core isn't dotted numbers.
    QList<int> numericParts(const QString& arg_version);

    //Plain dotted releases only: "1.21.4", "26.1"
    bool isRelease(const QString& arg_version);

    //Pre-releases and release candidates count as snapshots
    VersionInfo::eReleaseTypes guessReleaseType(const QString& arg_version);

    //Compares numeric cores, padding missing parts with zero.
    //Returns <0, 0, >0. Unparseable versions sort before parseable ones.
    int compare(const QString& arg_left, const QString& arg_right);

    bool isAtLeast(const QString& arg_version, const QString& arg_minimum);

    //Sorts newest first, keeping input order for equal cores
    void sortNewestFirst(QStringList& arg_versions);
}
