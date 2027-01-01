//---------------------------------------------------------------------------
// Filename: JavaRuntimeManager.h
// Author: Charles Bassani
// Description: Keeps the list of installed java runtimes and matches them to
//              the java versions mc releases need
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QList>
#include <QObject>
#include <QPointer>
#include <QThread>
#include <atomic>

#include "../java/JavaRuntimeListModel.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class JavaRuntimeManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(JavaRuntimeListModel* runtimeListModel READ runtimeListModel CONSTANT)
    Q_PROPERTY(int installedMemoryMb READ installedMemoryMb CONSTANT)
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged)

public:
    //-----------------------------------------------------------------------
    // Singleton Setup
    //-----------------------------------------------------------------------
    JavaRuntimeManager(const JavaRuntimeManager&) = delete;
    JavaRuntimeManager(JavaRuntimeManager&&) = delete;
    JavaRuntimeManager& operator=(const JavaRuntimeManager&) = delete;
    JavaRuntimeManager& operator=(JavaRuntimeManager&&) = delete;
    static JavaRuntimeManager& instance();

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    //Scans in the background; the model updates when it finishes
    Q_INVOKABLE void rescan();

    //Checks a user-chosen executable and adds it to the list
    Q_INVOKABLE void addCustomRuntime(const QString& arg_path);

    //Oldest java major version that runs the mc version
    Q_INVOKABLE static int requiredJavaMajor(const QString& arg_minecraftVersion);

    //-1 when the runtime hasn't been detected
    Q_INVOKABLE int majorVersionOf(const QString& arg_path) const;

    //Explains why the runtime can't run the mc version, empty when it can
    //or when that isn't known yet
    Q_INVOKABLE QString compatibilityWarning(const QString& arg_path,
                                             const QString& arg_minecraftVersion) const;

    //Runtime to use when none was chosen: the PATH default when it's new
    //enough, otherwise the closest detected match. Empty means PATH java.
    Q_INVOKABLE QString bestRuntimeFor(const QString& arg_minecraftVersion) const;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    JavaRuntimeListModel* runtimeListModel();
    int installedMemoryMb() const;
    bool scanning() const;

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit JavaRuntimeManager(QObject* argp_parent = nullptr);
    ~JavaRuntimeManager() override;

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    const JavaRuntimeInfo* mf_find(const QString& arg_path) const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    JavaRuntimeListModel m_runtimeListModel;
    QPointer<QThread> mp_scanThread;
    QList<QPointer<QThread>> m_checkThreads;
    std::atomic_bool m_shuttingDown{false};
    bool m_scanning = false;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void scanningChanged();
    void customRuntimeAdded(const QString& arg_path);
    void customRuntimeRejected(const QString& arg_path, const QString& arg_reason);
};
