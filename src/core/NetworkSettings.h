//---------------------------------------------------------------------------
// Filename: NetworkSettings.h
// Author: Charles Bassani
// Description: Settings for network interface
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class NetworkSettings : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(int concurrentOperations READ concurrentOperations WRITE setConcurrentOperations NOTIFY concurrentOperationsChanged)

public:
    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    int concurrentOperations() const;

    void setConcurrentOperations(const int arg_concurrent);

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    int m_concurrentOperations = 6;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void concurrentOperationsChanged();
};
