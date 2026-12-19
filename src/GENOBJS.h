// Interface for GENOBJS.cpp.
#ifndef GENOBJS_INC_H
#define GENOBJS_INC_H

#include "globals.h"
#include "LEVELGEN.h"
#include "DOUBLEBUFFER.h"

// Forward declarations for large/opaque types
struct CBody;
struct CSuper;
struct EditorOutModel;
struct EditorInModel;
struct LevelGenerator;
struct CBruce;
struct CBaddy;
struct SModel;
struct SHook;
struct CPowerUp;

// Additional shared forward declarations
struct CBit;
struct CGlow;
struct CSpecialDisplay;
struct CFlatBit;
struct Font;
struct TextEffect;
struct FontManager;
struct RailPoint;
struct SCardHead;
struct SCamera;
struct STexWibVertInfo;
struct SViewport;
struct SColCache;
struct SLineInfo;
struct STexWibItemInfo;
struct SBlockHeader;
struct ControllerData;
struct SDoubleBuffer;

// Editor-model point and bounds records (defined in GENOBJS.cpp) and
// environment items.
struct ModelPoint;
struct ModelBounds;
struct Item;

#endif // GENOBJS_INC_H
