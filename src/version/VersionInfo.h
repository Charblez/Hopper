//---------------------------------------------------------------------------
// Filename: VersionInfo.h
// Author: Charles Bassani
// Description: Data container for mc versions
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>
#include <QDateTime>
#include <qqml.h>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct VersionInfo
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_GADGET
    Q_PROPERTY(QString version MEMBER version CONSTANT)
    Q_PROPERTY(eReleaseTypes releaseType MEMBER releaseType CONSTANT)
    Q_PROPERTY(QDateTime releaseTime MEMBER releaseTime CONSTANT)

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum eReleaseTypes
    {
        RELEASE = 0,
        SNAPSHOT,
        OLD_BETA,
        OLD_ALPHA,
        CUSTOM
    };
    Q_ENUM(eReleaseTypes)

    //-----------------------------------------------------------------------
    // Operator Overloads
    //-----------------------------------------------------------------------
    bool operator==(const VersionInfo& arg_check) const
    {
        return arg_check.version == version
               && arg_check.releaseType == releaseType
               && arg_check.releaseTime == releaseTime;
    }

    bool operator!=(const VersionInfo& arg_check) const
    {
        return arg_check.version != version
               || arg_check.releaseType != releaseType
               || arg_check.releaseTime != releaseTime;
    }

    //-----------------------------------------------------------------------
    // Public Variables
    //-----------------------------------------------------------------------
    QString version;
    eReleaseTypes releaseType;
    QDateTime releaseTime;
};
Q_DECLARE_METATYPE(VersionInfo)
