#include "Server.h"

Server::Server(QObject *argp_parent)
    : QObject(argp_parent) {}

void Server::start()
{
    //implement later
}

void Server::stop()
{
    //implement later
}

void Server::signEula()
{
    //implement later
}

void Server::remove()
{
    //implement later
}

QString Server::name() const { return m_name; }
QDateTime Server::creationDateTime() const { return m_creationDateTime; }
VersionInfo Server::versionInfo() const { return m_versionInfo; }
FlavorInfo Server::flavorInfo() const { return m_flavorInfo; }
QString Server::secondary() const { return m_secondary; }
int Server::javaXms() const { return m_javaXms; }
int Server::javaXmx() const { return m_javaXmx; }
QString Server::javaBinary() const { return m_javaBinary; }
QStringList Server::javaArgs() const { return m_javaArgs; }
QDir Server::serverDir() const { return m_serverDir; }
Server::eServerStatus Server::status() const { return m_status; }
bool Server::hasIcon() const { return m_hasIcon; }

void Server::setName(const QString &arg_name)
{
    if(arg_name != m_name)
    {
        m_name = arg_name;
        emit nameChanged();
    }
}

void Server::setCreationDateTime(const QDateTime& arg_date)
{
    if(arg_date != m_creationDateTime)
    {
        m_creationDateTime = arg_date;
        emit creationDateTimeChanged();
    }
}

void Server::setVersionInfo(const VersionInfo &arg_info)
{
    if(arg_info != m_versionInfo)
    {
        m_versionInfo = arg_info;
        emit versionInfoChanged();
    }
}

void Server::setFlavorInfo(const FlavorInfo &arg_info)
{
    if(arg_info != m_flavorInfo)
    {
        m_flavorInfo = arg_info;
        emit flavorInfoChanged();
    }
}

void Server::setSecondary(const QString &arg_secondary)
{
    if(arg_secondary != m_secondary)
    {
        m_secondary = arg_secondary;
        emit secondaryChanged();
    }
}

void Server::setJavaXms(const int arg_xms)
{
    if(arg_xms != m_javaXms)
    {
        m_javaXms = arg_xms;
        emit javaXmsChanged();
    }
}

void Server::setJavaXmx(const int arg_xmx)
{
    if(arg_xmx != m_javaXmx)
    {
        m_javaXmx = arg_xmx;
        emit javaXmxChanged();
    }
}

void Server::setJavaBinary(const QString &arg_javaBinary)
{
    if(arg_javaBinary != m_javaBinary)
    {
        m_javaBinary = arg_javaBinary;
        emit javaBinaryChanged();
    }
}

void Server::setJavaArgs(const QStringList &arg_args)
{
    if(arg_args != m_javaArgs)
    {
        m_javaArgs = arg_args;
        emit javaArgsChanged();
    }
}

void Server::setServerDir(const QDir &arg_dir)
{
    if(arg_dir != m_serverDir)
    {
        m_serverDir = arg_dir;
        emit serverDirChanged();
    }
}

void Server::setStatus(const eServerStatus arg_status)
{
    if(arg_status != m_status)
    {
        m_status = arg_status;
        emit statusChanged();
    }
}

void Server::setHasIcon(const bool arg_has)
{
    if(arg_has != m_hasIcon)
    {
        m_hasIcon = arg_has;
        emit hasIconChanged();
    }
}

