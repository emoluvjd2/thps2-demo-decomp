#ifndef THPS2_M3D_H
#define THPS2_M3D_H

#include "TYPES.h"

/** Item flags used by the renderer, collision queries and visibility pass. */
enum M3dItemFlags {
    M3dItem_HiddenInView1 = 0x01,
    M3dItem_Super = 0x02,
    M3dItem_UsePoseBuffer = 0x04,
    M3dItem_TestWater = 0x08,
    M3dItem_SkipLineCollision = 0x20,
    M3dItem_HiddenInView2 = 0x40,
    M3dItem_HiddenInBothViews = M3dItem_HiddenInView1 | M3dItem_HiddenInView2,
    M3dItem_DynamicLighting = 0x80,
    M3dItem_Scaled = 0x200,
    M3dItem_UseRGB = 0x400,
    M3dItem_UseTransparency = 0x800,
    M3dItem_ForceCull = 0x1000,
    M3dItem_ExtendFarPlane = 0x2000,
    M3dItem_ReflectionMapping = 0x4000,
    M3dItem_Culled = 0x8000
};

struct SCamera;
struct SViewport;
struct CSuper;

/** Packed PS1 line colours, with red in the low byte. */
enum M3dWireColor {
    M3dWireRed = 0x000080,
    M3dWireGreen = 0x008000,
    M3dWirePurple = 0x800080,
    M3dWireYellow = 0x008080,
    M3dWireDarkRed = 0x202060
};

/** Records whether the current render pass displayed a model. */
extern Sint32 GModelVideoDisplayed;

/** Ordering-table base selected for the active render pass. */
extern Uint32 *CurrentOrderingTable;

/** Primary ordering-table depth bias used by model rendering. */
extern Sint16 M3d_OTPushback;

/** Secondary ordering-table depth bias used by model rendering. */
extern Sint16 M3d_OTPushback2;

/** Optional colour override used while rendering wireframe geometry. */
extern Sint32 ForceWireFrameColor;

/** Configure the renderer for a camera, viewport, and ordering table. */
void M3d_RenderSetup(
    SCamera *camera, SViewport *viewport, Uint32 *orderingTable);

/** Restore shared renderer state after an item-rendering pass. */
void M3d_RenderCleanup(void);

/** Render a linked list of scene items. */
void M3d_Render(void *items);

/** Render a linked list of background scene items. */
void M3d_RenderBackground(void *items);

/** Build the current articulated-model transform for an object. */
void M3d_BuildTransform(CSuper *object);

/** Per-vertex texture-wibble amplitudes and phases. */
struct STexWibVertInfo {
    Uint8 u;
    Uint8 v;
    Uint8 uAmpPhase;
    Uint8 vAmpPhase;
};

#endif // THPS2_M3D_H
