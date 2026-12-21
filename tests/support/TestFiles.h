//---------------------------------------------------------------------------
// Filename: TestFiles.h
// Author: Charles Bassani
// Description: File helpers shared by the test executables
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QString>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
//Creates missing parent folders; fails the running test when unwritable
void writeFile(const QString& path, const QByteArray& contents);

//Empty when the file can't be read
QByteArray readFile(const QString& path);

QByteArray gzip(const QByteArray& data);
