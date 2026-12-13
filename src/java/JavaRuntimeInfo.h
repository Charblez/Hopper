//---------------------------------------------------------------------------
// Filename: JavaRuntimeInfo.h
// Author: Charles Bassani
// Description: Data container for an installed java runtime
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>
#include <qqml.h>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct JavaRuntimeInfo
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_GADGET
    Q_PROPERTY(QString path MEMBER path CONSTANT)
    Q_PROPERTY(QString version MEMBER version CONSTANT)
    Q_PROPERTY(int majorVersion MEMBER majorVersion CONSTANT)
    Q_PROPERTY(QString source MEMBER source CONSTANT)
    Q_PROPERTY(QString label READ label CONSTANT)

public:
    //-----------------------------------------------------------------------
    // Operator Overloads
    //-----------------------------------------------------------------------
    bool operator==(const JavaRuntimeInfo& arg_check) const
    {
        return arg_check.path == path && arg_check.version == version;
    }

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QString label() const
    {
        const QString name = majorVersion > 0 ? QString("Java %1").arg(majorVersion) : QString("Java");
        return path == "java" ? name + " (system default)" : name + " (" + source + ")";
    }

    //-----------------------------------------------------------------------
    // Public Variables
    //-----------------------------------------------------------------------
    QString path;               //Executable path, or "java" for the PATH default
    QString version;            //Full version string, such as "21.0.4"
    int majorVersion = -1;      //-1 when unknown
    QString source;             //Where it was found, such as "JAVA_HOME"
};
Q_DECLARE_METATYPE(JavaRuntimeInfo)
