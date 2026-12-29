// Shared declaration of the textured-ribbon transient-bit type.
#ifndef CTEXTUREDRIBBON_INC_H
#define CTEXTUREDRIBBON_INC_H

#include "TYPES.h"
#include "CSPECIALDISPLAY.h"
#include "TEXTURE.h"
#include "SRIBBONPOINT.h"

/** A special-display bit rendered as a chain of textured ribbon points. */
struct CTexturedRibbon : CSpecialDisplay {
    Uint8 mTrail;
    Texture *mpTex;
    Uint8 mDontDisplay;
    Sint32 mU;
    Sint32 mV;
    Sint32 mDv;
    Sint32 mWibble;
    Sint32 mNumPoints;
    SRibbonPoint *mpPoints;

    /** Construct a textured ribbon with the requested point count. */
    CTexturedRibbon(Sint32 NumPoints, Sint32 LeaveTrail);
    /** Release the ribbon's points. */
    ~CTexturedRibbon();
    /** Bind the texture identified by the asset checksum. */
    void SetTexture(Uint32 Checksum);
    /** Render the ribbon into the current viewport ordering table. */
    void Display();
};

#endif // CTEXTUREDRIBBON_INC_H
