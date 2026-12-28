//---------------------------------------------------------------------------
// Filename: DefaultsSettings.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "DefaultsSettings.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
int DefaultsSettings::javaXms() const { return m_javaXms; }
int DefaultsSettings::javaXmx() const { return m_javaXmx; }
QString DefaultsSettings::javaBinary() const { return m_javaBinary; }
QString DefaultsSettings::javaArgs() const { return m_javaArgs; }

void DefaultsSettings::setJavaXms(const int arg_xms)
{
    if(arg_xms != m_javaXms)
    {
        m_javaXms = arg_xms;
        emit javaXmsChanged();
    }
}

void DefaultsSettings::setJavaXmx(const int arg_xmx)
{
    if(arg_xmx != m_javaXmx)
    {
        m_javaXmx = arg_xmx;
        emit javaXmxChanged();
    }
}

void DefaultsSettings::setJavaBinary(const QString& arg_binary)
{
    if(arg_binary != m_javaBinary)
    {
        m_javaBinary = arg_binary;
        emit javaBinaryChanged();
    }
}

void DefaultsSettings::setJavaArgs(const QString& arg_args)
{
    if(arg_args != m_javaArgs)
    {
        m_javaArgs = arg_args;
        emit javaArgsChanged();
    }
}
