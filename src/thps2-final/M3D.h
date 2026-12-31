#ifndef THPS2_M3D_H
#define THPS2_M3D_H

#include "TYPES.h"

/** Item flags used by the renderer, collision queries and visibility pass. */
enum M3dItemFlags {
    ITEMFLAGS_INACTIVE = 0x01,
    ITEMFLAGS_ISSUPER = 0x02,
    ITEMFLAGS_POSED = 0x04,
    ITEMFLAGS_INWATER = 0x08,
    ITEMFLAGS_NONCOLLIDABLE = 0x20,
    ITEMFLAGS_INACTIVE2 = 0x40,
    ITEMFLAGS_INACTIVEINBOTH = ITEMFLAGS_INACTIVE | ITEMFLAGS_INACTIVE2,
    ITEMFLAGS_LIT = 0x80,
    /** The item is a CPlatform. */
    ITEMFLAGS_ISPLATFORM = 0x100,
    ITEMFLAGS_SCALED = 0x200,
    ITEMFLAGS_RGB = 0x400,
    ITEMFLAGS_TRN = 0x800,
    ITEMFLAGS_INVISIBLE = 0x1000,
    ITEMFLAGS_IGNOREDPQ = 0x2000,
    ITEMFLAGS_REFLECTIONMAPPED = 0x4000,
    ITEMFLAGS_CULL = 0x8000
};

/** Color of the items that the menus and the editor show. Without ITEMFLAGS_RGB it has no effect. */
enum { DefaultItemRGB = 0x00FF00 };

/** Most vertices of a model that the fast path draws, with those that other models share. */
enum { MaxFastVertices = 100 };

struct SCamera;
struct SViewport;
struct CSuper;
class CItem;

/** Packed PS1 line colors, with red in the low byte. */
enum M3dWireColor { M3dWireRed = 0x000080, M3dWireGreen = 0x008000, M3dWirePurple = 0x800080, M3dWireYellow = 0x008080, M3dWireDarkRed = 0x202060 };

/** Set when a model that shows a movie is drawn. */
extern Sint32 GModelVideoDisplayed;

/** Ordering-table base selected for the active render pass. */
extern Uint32 *CurrentOrderingTable;

/** Primary ordering-table depth bias used by model rendering. */
extern Sint16 M3d_OTPushback;

/** Secondary and third ordering-table depth biases used by model rendering. */
extern Sint16 M3d_OTPushback2;
extern Sint16 M3d_OTPushback3;

/** Whether a shadow is being drawn, and its color. */
extern Sint32 Patch_Black;
extern Uint32 GShadowColor;

/** Set to 0 for some models. Nothing reads it. */
extern Sint32 RenderModelFlags;

/** Optional color override used while rendering wireframe geometry. */
extern Sint32 ForceWireFrameColor;

/** Wireframe passes selected by the model renderer. */
enum M3dWireframeMode { WIREFRAME_NONE = 0, WIREFRAME_JUST = 1, WIREFRAME_HIDDEN = 2, WIREFRAME_TEXTURED = 3 };

/** Wireframe mode of the wireframe cheat, an M3dWireframeMode. */
extern Sint32 M3d_WireframeMode;

/** Configure the renderer for a camera, viewport, and ordering table. */
void M3d_RenderSetup(SCamera *pCamera, SViewport *pVP, Uint32 *ot);

/** Restore the drawing area of the viewport and draw the widescreen bars. */
void M3d_RenderCleanup(void);

/** Set the current camera and work out the view volume for it. */
void M3d_RenderSetupCamera(SCamera *pCamera);

/** Render a linked list of scene items. */
void M3d_Render(void *p);

/** Render a linked list of background scene items. */
void M3d_RenderBackground(void *p);

/** Build the current articulated-model transform for an object. */
void M3d_BuildTransform(CSuper *pSuper);

/** Move the textures of a region that ripple. */
void M3d_PreprocessWibblyTextures(Sint32 Region);

/** Draw a flattened skater as a shadow, in the shadow color. */
void M3d_RenderSuperQuick(CItem *p);

/** Per-vertex texture-wibble amplitudes and phases. */
struct STexWibVertInfo
{
    Uint8 u;
    Uint8 v;
    Uint8 uAmpPhase;
    Uint8 vAmpPhase;
};

#endif // THPS2_M3D_H
