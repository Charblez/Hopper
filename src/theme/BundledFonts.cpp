//---------------------------------------------------------------------------
// Filename: BundledFonts.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "BundledFonts.h"
//---------------------------------------------------------------------------

#include <QFontDatabase>

#include "src/core/Logging.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
bool BundledFonts::install()
{
    static const bool installed = []() {
        bool ok = true;
        for(const char* file : {"Inter-Regular.ttf", "Inter-Medium.ttf", "Inter-SemiBold.ttf"})
        {
            const QString path = QStringLiteral(":/qt/qml/Hopper/rsc/fonts/") + QLatin1String(file);
            if(QFontDatabase::addApplicationFont(path) != -1) continue;
            qCWarning(THEME) << "Could not load bundled font" << path;
            ok = false;
        }
        return ok;
    }();
    return installed;
}
