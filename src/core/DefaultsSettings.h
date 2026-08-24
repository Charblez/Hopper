//---------------------------------------------------------------------------
// Filename: DefaultsSettings.h
// Author: Charles Bassani
// Description: Settings for default app values
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class DefaultsSettings : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(int javaXms READ javaXms WRITE setJavaXms NOTIFY javaXmsChanged)
    Q_PROPERTY(int javaXmx READ javaXmx WRITE setJavaXmx NOTIFY javaXmxChanged)
    Q_PROPERTY(QString javaBinary READ javaBinary WRITE setJavaBinary NOTIFY javaBinaryChanged)
    Q_PROPERTY(QStringList javaArgs READ javaArgs WRITE setJavaArgs NOTIFY javaArgsChanged)

public:
    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    int javaXms() const { return m_javaXms; }
    int javaXmx() const { return m_javaXmx; }
    QString javaBinary() const { return m_javaBinary; }
    QStringList javaArgs() const { return m_javaArgs; }

    void setJavaXms(const int arg_xms)
    {
        if(arg_xms != m_javaXms)
        {
            m_javaXms = arg_xms;
            emit javaXmsChanged();
        }
    }

    void setJavaXmx(const int arg_xmx)
    {
        if(arg_xmx != m_javaXmx)
        {
            m_javaXmx = arg_xmx;
            emit javaXmxChanged();
        }
    }

    void setJavaBinary(const QString& arg_binary)
    {
        if(arg_binary != m_javaBinary)
        {
            m_javaBinary = arg_binary;
            emit javaBinaryChanged();
        }
    }

    void setJavaArgs(const QStringList& arg_args)
    {
        if(arg_args != m_javaArgs)
        {
            m_javaArgs = arg_args;
            emit javaArgsChanged();
        }
    }

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    int m_javaXms;
    int m_javaXmx;
    QString m_javaBinary;
    QStringList m_javaArgs;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void javaXmsChanged();
    void javaXmxChanged();
    void javaBinaryChanged();
    void javaArgsChanged();
};
