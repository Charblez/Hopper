//---------------------------------------------------------------------------
// Filename: GamePaths.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "GamePaths.h"
//---------------------------------------------------------------------------

#include "src/core/FileSystemStager.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QString s_root;
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QDir GamePaths::root()
{
    return QDir(s_root.isEmpty() ? FileSystemStager::directoryPath("minecraft") : s_root);
}

QDir GamePaths::versions() { return QDir(root().filePath("versions")); }
QDir GamePaths::libraries() { return QDir(root().filePath("libraries")); }
QDir GamePaths::assets() { return QDir(root().filePath("assets")); }
QDir GamePaths::runtimes() { return QDir(root().filePath("runtimes")); }
void GamePaths::setRoot(const QString& arg_path) { s_root = arg_path; }
