// Public display services, screen size and frame submission.
#ifndef DBAPI_INC_H
#define DBAPI_INC_H

#include "TYPES.h"

/** Dimensions of the gameplay display in pixels. */
static const Sint32 SCREENWIDTH = 512;
static const Sint32 SCREENHEIGHT = 240;

/** Lines of video memory for each of the two screens; the second lies this far below the first. */
static const Sint32 DbFrameBufferHeight = 256;

/** Each viewport gets its own depth range after the two panel entries. */
static const Sint32 DbPanelEntries = 2;
static const Sint32 OTSIZE = 4096;

/** GPU polygon cursors use the buffer address with the high bit cleared. */
static const Uint32 DbCachedAddressMask = 0x7FFFFFFF;

/** Color both screens are cleared to, 0xRRGGBB, or DbNoClear. */
extern Uint32 Db_SkyColor;

/** Black, for a sky that is still cleared to and for the color of the fog, and the value that stops the clearing. */
enum { DbBlackSky = 0x80000000 };
enum { DbNoClear = -1 };

/** Current write cursor in the active polygon command buffer. */
extern Uint32 *pPoly;

/** Return the number of entries in each ordering table. */
Sint32 Db_OTSize(void);
/** Clear the screens to Db_SkyColor from now on. */
void Db_UpdateSky(void);
/** Wait until the current buffer is free, and start a frame in it. */
void Db_WaitRender(void);
/**
 * Show the frames that are ready and draw the next ones, at every vertical blank.
 * Its result is never set or read.
 */
Sint32 Db_Vblank(void);
/** Hand the finished frame to the GPU and go on with the other buffer. */
void Db_Render(void);
/** Install the callback for finished drawing. */
void Db_InitAtStart(void);
/** Give back the polygon buffers and ordering tables. */
void Db_Reset(void);
/** Set up both screens. */
void Db_Init(Sint32 polySize, Sint32 otSize, bool blank, bool longPanel);
/** Give both screens their polygon buffers and ordering tables. */
void Db_AllocateBuffers(Sint32 polySize, Sint32 otSize, bool longPanel);
/** Go on with the other buffer without drawing this one, and clear it. */
void Db_FlipClear(void);
/** Show the current buffer and draw its frame at once. */
void Db_DisplayDraw(void);
/** Show the other screen buffer. */
void Db_FlipScreens(void);

#endif // DBAPI_INC_H
