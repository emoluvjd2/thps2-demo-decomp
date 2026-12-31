// The 3D icon that shows the way to the other skater in a game of tag.

#include "ICON3D.h"
#include "M3D.h"
#include "M3DMATHS.h"
#include "SCAMERA.h"
#include "SPOOL.h"

/** The checksum of the icon's model. */
#define ICON_MODEL 0x4605A8D0

/** How far the icon is above its place, and how far it leans. */
enum { IconLift = 20 * ONE, IconTilt = 384 };

/** The camera only the icon is seen through. */
SCamera IconCamera;

/** Create the icon at a quarter of its model's size, tilted toward the viewer. */
CIcon3d::CIcon3d(Sint32 ScreenX, Sint32 ScreenY)
{
    mPos.vx = ScreenX;
    mPos.vy = ScreenY - IconLift;
    mAngles.vx = IconTilt;
    mAngles.vz = 0;
    mFlags |= ITEMFLAGS_SCALED;
    mScale.Set(ONE / 4, ONE / 4, ONE / 4);
    InitItem("items");
    mModel = Spool_GetModel(ICON_MODEL, mRegion);
}

/** Destroy the icon. */
CIcon3d::~CIcon3d()
{
}

/** Whether models turn about their axes in the order Z, X, Y; set while the icon is drawn. */
Sint32 M3d_RotateZXY = 0;

/** Nothing uses this one. */
static Sint32 UnusedIconState = 0;

/**
 * Draw the icon from a camera that stands 100 units in front of it and looks straight
 * ahead. The icon is a little above the middle.
 */
void CIcon3d::Display()
{
    M3dMaths_SetIdentityRotation(&IconCamera.Transform);
    IconCamera.Position.vx = 0;
    IconCamera.Position.vy = 0;
    IconCamera.Position.vz = -100;
    TransMatrix(&IconCamera.Transform, &IconCamera.Position);
    M3d_RenderSetupCamera(&IconCamera);

    M3d_RotateZXY = 1;
    M3d_Render(this);
    M3d_RotateZXY = 0;
}
