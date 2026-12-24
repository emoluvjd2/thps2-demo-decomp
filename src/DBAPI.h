// Public display services, screen size and frame submission.
#ifndef DBAPI_INC_H
#define DBAPI_INC_H

#include "TYPES.h"

/** Dimensions of the gameplay display in pixels. */
static const Sint32 DbScreenWidth = 512;
static const Sint32 DbScreenHeight = 240;

/** Each viewport gets its own depth range after the two panel entries. */
static const Sint32 DbPanelEntries = 2;
static const Sint32 DbViewportEntries = 4096;

/** GPU polygon cursors use the buffer address with the high bit cleared. */
static const Uint32 DbCachedAddressMask = 0x7FFFFFFF;

/** Packed clear colour installed in both display-buffer draw environments. */
extern Uint32 Db_SkyColor;

/** Current write cursor in the active polygon command buffer. */
extern Uint32 *pPoly;

Sint32 Db_OTSize(void);
void Db_UpdateSky(void);
void Db_WaitRender(void);
void Db_Render(void);
void Db_InitAtStart(void);
void Db_Reset(void);
void Db_Init(void);
void Db_FlipClear(void);
void Db_DisplayDraw(void);

#endif // DBAPI_INC_H
