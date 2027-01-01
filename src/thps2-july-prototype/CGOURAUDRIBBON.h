#ifndef THPS2_CGOURAUDRIBBON_H
#define THPS2_CGOURAUDRIBBON_H

#include "TYPES.h"
#include "CSPECIALDISPLAY.h"
#include "SRIBBONPOINT.h"

/** Special-display ribbon with interpolated vertex colors. */
struct CGouraudRibbon : CSpecialDisplay
{
    Sint32 mTrail;
    Sint32 mNumPoints;
    SRibbonPoint *mpPoints;

    /** Destroy the ribbon and its points. */
    ~CGouraudRibbon();
    /** Render the Gouraud-shaded ribbon into the current primitive buffer. */
    void Display();
};

#endif // THPS2_CGOURAUDRIBBON_H
