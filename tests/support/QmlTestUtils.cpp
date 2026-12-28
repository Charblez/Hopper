//---------------------------------------------------------------------------
// Filename: QmlTestUtils.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "QmlTestUtils.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QQmlError>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSet>
#include <QSignalSpy>
#include <QtTest>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void capture(QQuickWindow& window, const QString& name)
{
    const QString dir = qEnvironmentVariable("HOPPER_TEST_SCREENSHOT_DIR");
    if(dir.isEmpty()) return;
    QTest::qWait(250);
    QVERIFY(window.grabWindow().save(QDir(dir).filePath(name + ".png")));
}

QObject* findObject(QObject* root, const QString& name)
{
    QList<QObject*> pending = {root};
    QSet<QObject*> seen;
    while(!pending.isEmpty())
    {
        QObject* object = pending.takeFirst();
        if(!object || seen.contains(object)) continue;
        seen.insert(object);
        if(object->objectName() == name) return object;
        pending += object->children();
        if(auto* item = qobject_cast<QQuickItem*>(object))
            for(QQuickItem* child : item->childItems()) pending.append(child);
        if(auto* content = object->property("contentItem").value<QObject*>()) pending.append(content);
    }
    return nullptr;
}

QStringList warningsOf(const QSignalSpy& spy)
{
    QStringList out;
    for(const auto& emission : spy)
        for(const auto& warning : qvariant_cast<QList<QQmlError>>(emission.first()))
            out << warning.toString();
    return out;
}
