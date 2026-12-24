// Shared declaration of the textured-ribbon transient-bit type.
#ifndef CTEXTUREDRIBBON_INC_H
#define CTEXTUREDRIBBON_INC_H

#include "TYPES.h"
#include "CSPECIALDISPLAY.h"
#include "TEXTURE.h"
#include "SRIBBONPOINT.h"

/** A special-display bit rendered as a chain of textured ribbon points. */
struct CTexturedRibbon : CSpecialDisplay {
    u8 mTrail;
    Texture *mpTex;
    u8 mDontDisplay;
    s32 mU;
    s32 mV;
    s32 mDv;
    s32 mWibble;
    s32 mNumPoints;
    SRibbonPoint *mpPoints;

    /** Construct a textured ribbon with the requested point count. */
    CTexturedRibbon(s32 NumPoints, s32 LeaveTrail);
    ~CTexturedRibbon();
    /** Bind the texture identified by the asset checksum. */
    void SetTexture(u32 Checksum);
    /** Render the ribbon into the current viewport ordering table. */
    void Display();
};

#endif // CTEXTUREDRIBBON_INC_H
