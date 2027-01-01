// The 3D icon that shows the way to the other skater in a game of tag.
#ifndef ICON3D_INC_H
#define ICON3D_INC_H

#include "CITEM.h"

/** A model from the shared items region, drawn in front of a fixed camera. */
class CIcon3d : public CItem
{
public:
    /** Place the icon, in world units from the center of the screen. */
    CIcon3d(Sint32 ScreenX, Sint32 ScreenY);
    virtual ~CIcon3d();
    /** Draw the icon through a camera of its own. */
    void Display();

private:
    /** Room for the place on the screen; never filled in. */
    Sint32 mScreenX;
    Sint32 mScreenY;
};

/** Set to turn items about the Z, X and Y axes in that order, as the icon is. */
extern Sint32 M3d_RotateZXY;

#endif // ICON3D_INC_H
