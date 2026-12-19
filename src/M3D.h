#ifndef THPS2_M3D_H
#define THPS2_M3D_H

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

/** Dimensions of the active display, in pixels. */
extern unsigned int Xres, Yres;

/** Horizontal and vertical pixel aspect corrections in 4.12 fixed point. */
extern int PixelAspectX, PixelAspectY;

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

/** Optional colour override used while rendering wireframe geometry. */
extern int ForceWireFrameColor;

/** Ordering-table base selected for the active render pass. */
extern unsigned int *CurrentOrderingTable;

/** Primary ordering-table depth bias used by model rendering. */
extern short M3d_OTPushback; // 0x800DC5A8

/** Secondary ordering-table depth bias used by model rendering. */
extern short M3d_OTPushback2; // 0x800DC5AA

/** Records whether the current render pass displayed a model. */
extern int GModelVideoDisplayed; // 0x800DC5C0

/** Configure the renderer for a camera, viewport, and ordering table. */
void M3d_RenderSetup(
    SCamera *camera, SViewport *viewport, unsigned int *orderingTable);

/** Restore shared renderer state after an item-rendering pass. */
void M3d_RenderCleanup(void);

/** Render a linked list of scene items. */
void M3d_Render(void *items);

/** Render a linked list of background scene items. */
void M3d_RenderBackground(void *items);

/** Build the current articulated-model transform for an object. */
void M3d_BuildTransform(CSuper *object);

// Vertex-workspace and texture-wibble record structures, used by M3D.cpp,
// M3DINIT.cpp and M3DELIPS.cpp.

/** Projected screen coordinate and clipping state. */
struct SProjectedVertex {
    short X;
    short Y;
    short z;
    unsigned short Outcode;
};

/** Rotated screen coordinate with its packed special field. */
struct SRotatedVertex {
    short x;
    short y;
    unsigned int Special;
};

/** Per-vertex texture-wibble amplitudes and phases. */
struct STexWibVertInfo {
    unsigned char u;
    unsigned char v;
    unsigned char uAmpPhase;
    unsigned char vAmpPhase;
};

/** Header preceding each inline group of texture-wibble vertex records. */
struct STexWibItemInfo {
    unsigned int ItemOffset;
    short uVel;
    short vVel;
    int Frequency;
    unsigned short NumFaces;
    unsigned char ZeroUAmplitudes;
    unsigned char ZeroVAmplitudes;
};

#endif // THPS2_M3D_H
