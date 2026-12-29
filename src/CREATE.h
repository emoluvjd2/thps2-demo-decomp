// Building and changing the skaters made by the player.
#ifndef CREATE_INC_H
#define CREATE_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "STATS.h"

struct CSuper;

/** Entry of the created skater in Stats. */
enum { CreatedSkater = SkaterStatsCount - 1 };

/** Build the created skater for gameplay or front-end use. */
void Create_InitSkater(Sint32 forGame);

/** Initialize create-a-skater state for the front-end preview. */
void Create_InitSkaterFrontEnd(void);

/** Release create-a-skater state owned by the front-end preview. */
void Create_FreeSkaterFrontEnd(void);

/** Build the create-a-skater model into an existing skater object. */
void Create_BuildSkater(CSuper *pBuildSkater);

/** Release the current create-a-skater model and its owned resources. */
void Create_FreeSkater(void);

/** Record the source region's textures for the character editor. */
void Create_SaveTextures(void);

/** Return whether the source create-a-skater region is being processed. */
Sint32 Create_ProcessingSourcePSX(void);

/** Return whether the build create-a-skater region is being processed. */
Sint32 Create_ProcessingBuildPSX(void);

/** Return whether a selected-skater index denotes create-a-skater. */
Sint32 Create_UseSkater(Sint32 selectedSkater);

/** Run the create-a-skater front-end screen. */
Sint32 Create_Main(void);

/** Give the created skater the first choice of everything, the first time it is called. */
void Create_InitSystem(void);

/** Advance texture spooling; return nonzero once every file has loaded. */
Sint32 Create_SpoolTextures(void);

/** Start spooling the queued create-a-skater texture files. */
void Create_BeginSpooling(void);

/** One texture choice and its front-end label. */
struct _SCreateTexList {
    char *TextureName;
    char *FrontEndName;
};

typedef _SCreateTexList SCreateTexList;

/** One create-a-skater geometry choice and its texture-list slots. */
class CCreateTexSpec : public CClass {
public:
    /** Initialize one create-a-skater geometry and texture specification. */
    CCreateTexSpec(
        char *name, char *frontEndName, Sint32 hue,
        _SCreateTexList *list0, _SCreateTexList *list1,
        _SCreateTexList *list2, _SCreateTexList *list3);

    /** Return the geometry name used by this specification. */
    char *GetGeometryName();

    /** Return the front-end label used by this specification. */
    char *GetFrontEndName();

    /** Return one of this specification's four texture lists. */
    _SCreateTexList *GetTextureList(Sint32 i);

    /** Return this specification's default palette hue. */
    Sint32 GetDefaultHue();

    char mGeometryName[16];
    char mFrontEndName[32];
    _SCreateTexList *mpTextureList[4];
    Sint32 mDefaultHue;
};

/** Head geometry choices, ending with an unnamed entry. */
extern CCreateTexSpec HeadSpec[15];

/** Upper-body geometry choices, ending with an unnamed entry. */
extern CCreateTexSpec UpperBodySpec[7];

/** Lower-body geometry choices, ending with an unnamed entry. */
extern CCreateTexSpec LowerBodySpec[5];

struct SViewport;

/** Projection bounds used by the character editor's camera. */
extern SViewport CreateViewport;

#endif // CREATE_INC_H
