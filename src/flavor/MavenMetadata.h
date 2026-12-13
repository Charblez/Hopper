//---------------------------------------------------------------------------
// Filename: MavenMetadata.h
// Author: Charles Bassani
// Description: Reads artifact versions from a maven-metadata.xml document
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QXmlStreamReader>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace MavenMetadata
{
    //Returns false and sets arg_error when the document can't be parsed
    inline bool versions(const QByteArray& arg_data, QStringList& arg_versions, QString& arg_error)
    {
        arg_versions.clear();
        QXmlStreamReader xml(arg_data);
        while(!xml.atEnd())
        {
            xml.readNext();
            if(xml.isStartElement() && xml.name() == QStringLiteral("version"))
            {
                const QString version = xml.readElementText().trimmed();
                if(!version.isEmpty()) arg_versions.append(version);
            }
        }

        if(xml.hasError())
        {
            arg_error = "Maven metadata parse failed: " + xml.errorString();
            return false;
        }
        return true;
    }
}
