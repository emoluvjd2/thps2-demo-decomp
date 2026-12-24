#ifndef THPS2_SMODEL_H
#define THPS2_SMODEL_H

#include "TYPES.h"
#include "MODELDATA.h"

/** Model flags used by the loader, renderer and level editor. */
enum SModelFlags
{
    // The editor cursor leaves covered floors hidden when restoring other models.
    SModel_KeepFloorHidden = 0x02,
    SModel_HasLitFaces = 0x04,
    SModel_AllFacesNonSolid = 0x10,
    SModel_Hidden = 0x20,
    SModel_EnvironmentMapped = 0x40,
    SModel_HasSprites = 0x100,
    SModel_Video = 0x200,
    SModel_Wireframe = 0x400
};

/** End of a model's level-of-detail chain. */
enum { SModel_NoNextLOD = 0xffff };

/** The packed face list follows the 28-byte header, vertices and normals. */
static inline Sint32 ModelFaceOffset(Sint32 vertexCount, Sint32 normalCount)
{
    const Sint32 headerSize = sizeof(SModel) - sizeof(SVECTOR);
    return headerSize + (vertexCount + normalCount) * sizeof(SVECTOR);
}

#endif
