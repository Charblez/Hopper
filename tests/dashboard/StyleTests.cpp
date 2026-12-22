//---------------------------------------------------------------------------
// Filename: StyleTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "StyleTests.h"
//---------------------------------------------------------------------------

#include <QDirIterator>
#include <QFile>
#include <QFontInfo>
#include <QRegularExpression>
#include <QtTest>

#include "src/theme/BundledFonts.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void StyleTests::bundledFont()
{
    QVERIFY(BundledFonts::install());
    for(const QFont::Weight weight : {QFont::Normal, QFont::Medium, QFont::DemiBold})
    {
        QFont font("Inter");
        font.setWeight(weight);
        QCOMPARE(QFontInfo(font).family(), QString("Inter"));
        QCOMPARE(QFontInfo(font).weight(), int(weight));
    }
}

void StyleTests::textStylesOnly()
{
    //The loading page runs before the theme exists, the MOTD preview imitates
    //Minecraft, and icon initials scale with their icon
    const QStringList exempt = {"LoadingPage.qml", "MotdPreview.qml", "ServerIcon.qml"};
    static const QRegularExpression ownFont("\\bfont\\.(pixelSize|pointSize|weight|bold|family)\\s*:");

    int checked = 0;
    QDirIterator files(":/qt/qml/Hopper/qml", {"*.qml"}, QDir::Files, QDirIterator::Subdirectories);
    while(files.hasNext())
    {
        QFile file(files.next());
        ++checked;
        if(exempt.contains(files.fileName())) continue;
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto match = ownFont.match(QString::fromUtf8(file.readAll()));
        QVERIFY2(!match.hasMatch(), qPrintable(files.filePath() + " sets " + match.captured()
                                               + " instead of using a ThemeManager text style"));
    }
    QVERIFY(checked > 50);
}
