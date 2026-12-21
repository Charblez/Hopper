//---------------------------------------------------------------------------
// Filename: SystemMemory.h
// Author: Charles Bassani
// Description: How much memory this computer has
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

namespace SystemMemory
{
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Installed memory in MB, or 0 when the system doesn't say
    int installedMb();
}
