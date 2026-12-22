//---------------------------------------------------------------------------
// Filename: NetworkSettings.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NetworkSettings.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
int NetworkSettings::concurrentOperations() const { return m_concurrentOperations; }

void NetworkSettings::setConcurrentOperations(const int arg_concurrent)
{
    if(arg_concurrent < 1 || arg_concurrent > 64) return;
    if(arg_concurrent != m_concurrentOperations)
    {
        m_concurrentOperations = arg_concurrent;
        emit concurrentOperationsChanged();
    }
}
