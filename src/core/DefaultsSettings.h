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
    Q_PROPERTY(QString javaArgs READ javaArgs WRITE setJavaArgs NOTIFY javaArgsChanged)

public:
    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    int javaXms() const;
    int javaXmx() const;
    QString javaBinary() const;
    QString javaArgs() const;

    void setJavaXms(const int arg_xms);
    void setJavaXmx(const int arg_xmx);
    void setJavaBinary(const QString& arg_binary);
    void setJavaArgs(const QString& arg_args);

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    int m_javaXms = 1024;
    int m_javaXmx = 2048;
    QString m_javaBinary;
    QString m_javaArgs;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void javaXmsChanged();
    void javaXmxChanged();
    void javaBinaryChanged();
    void javaArgsChanged();
};
