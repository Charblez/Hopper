//---------------------------------------------------------------------------
// Filename: TestRunner.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "TestRunner.h"
//---------------------------------------------------------------------------

#include <QMetaMethod>
#include <QStringList>
#include <QTextStream>
#include <QtTest>

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QStringList functionsOf(const QObject& test)
    {
        static const QStringList reserved = {"initTestCase", "cleanupTestCase", "init", "cleanup"};
        QStringList functions;
        const QMetaObject* meta = test.metaObject();
        for(int i = meta->methodOffset(); i < meta->methodCount(); ++i)
        {
            const QMetaMethod method = meta->method(i);
            const QString name = QString::fromLatin1(method.name());
            if(method.methodType() == QMetaMethod::Slot && method.access() == QMetaMethod::Private
               && method.parameterCount() == 0 && !name.endsWith("_data") && !reserved.contains(name))
                functions.append(name);
        }
        return functions;
    }

    //"function:data tag" selects one row
    QString functionIn(const QString& argument)
    {
        return argument.section(':', 0, 0);
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
int runTestClasses(const QList<QObject*>& tests, int argc, char** argv)
{
    QStringList arguments;
    for(int i = 0; i < argc; ++i) arguments.append(QString::fromLocal8Bit(argv[i]));

    //Qt Test exits after listing one class, so list them all here
    if(arguments.contains("-functions"))
    {
        QTextStream output(stdout);
        for(const QObject* test : tests)
            for(const QString& function : functionsOf(*test)) output << function << "()\n";
        return 0;
    }

    QStringList known;
    for(const QObject* test : tests) known += functionsOf(*test);
    const auto isSelection = [&known](const QString& argument) { return known.contains(functionIn(argument)); };
    const bool selecting = std::any_of(arguments.cbegin() + 1, arguments.cend(), isSelection);

    int failures = 0;
    for(QObject* test : tests)
    {
        const QStringList own = functionsOf(*test);
        QStringList passed;
        bool selected = false;
        for(const QString& argument : std::as_const(arguments))
        {
            const bool isOwn = own.contains(functionIn(argument));
            if(isSelection(argument) && !isOwn) continue;
            selected = selected || isOwn;
            passed.append(argument);
        }
        if(selecting && !selected) continue;
        failures += QTest::qExec(test, passed);
    }

    //Exit codes wrap at 256, which could turn many failures into success
    return qMin(failures, 127);
}
