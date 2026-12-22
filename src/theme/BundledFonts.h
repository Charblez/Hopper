//---------------------------------------------------------------------------
// Filename: BundledFonts.h
// Author: Charles Bassani
// Description: Makes the fonts shipped inside the executable available
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

namespace BundledFonts
{
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Needs a QGuiApplication. Safe to call more than once. Returns false when a
    //font could not be loaded; Qt then falls back to a system font.
    bool install();
}
