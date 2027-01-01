// Public display services, screen size and frame submission.
#ifndef DBAPI_INC_H
#define DBAPI_INC_H

#include "TYPES.h"

/** Dimensions of the gameplay display in pixels: all the lines that a PAL screen of low resolution has. */
static const Sint32 SCREENWIDTH = 512;
static const Sint32 SCREENHEIGHT = 256;

/**
 * Lines of an NTSC screen. The menus that begin at MenuTop and the pictures of
 * Front_DisplayScreen still have them and stand in the middle of the PAL screen. Some things that
 * were not changed for PAL count with them too, such as the background image, the clipping of
 * single lines and the lower limit of the glows. The name is a best guess.
 */
static const Sint32 NTSCHEIGHT = 240;

/** Line of the television picture at which the display starts, to center it on a PAL set. The name is a best guess. */
static const Sint32 PALSCREENTOP = 18;

/** Lines of video memory for each of the two screens; the second lies this far below the first. */
static const Sint32 DbFrameBufferHeight = 256;

/** Each viewport gets its own depth range after the two panel entries. */
static const Sint32 DbPanelEntries = 2;
static const Sint32 OTSIZE = 4096;

/** GPU polygon cursors use the buffer address with the high bit cleared. */
static const Uint32 DbCachedAddressMask = 0x7FFFFFFF;

/** Color both screens are cleared to, 0xRRGGBB, or DbNoClear. */
extern Uint32 Db_SkyColor;

/** Black as the color that distant models fade to. */
enum { DbBlackSky = 0x80000000 };

/** Value of Db_SkyColor with which the screens are not cleared. */
enum { DbNoClear = -1 };

/** Current write cursor in the active polygon command buffer. */
extern Uint32 *pPoly;

/** Return the number of entries in each ordering table. */
Sint32 Db_OTSize(void);
/** Clear the screens to Db_SkyColor from now on. */
void Db_UpdateSky(void);
/** Wait until the current buffer is free, and start a frame in it. */
void Db_WaitRender(void);
/** Hand the finished frame to the GPU and go on with the other buffer. */
void Db_Render(void);
/** Install the callback for finished drawing. */
void Db_InitAtStart(void);
/** Forget the addresses of the polygon buffers. */
void Db_Reset(void);
/** Set up both screens with their polygon buffers and ordering tables. */
void Db_Init(void);
/** Go on with the other buffer without drawing this one, and clear it. */
void Db_FlipClear(void);
/** Show the current buffer and draw its frame at once. */
void Db_DisplayDraw(void);
/** Service the display on a vertical blank. It sets no result. */
Sint32 Db_Vblank(void);

#endif // DBAPI_INC_H
