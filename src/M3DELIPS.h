#ifndef M3DELIPS_INC_H
#define M3DELIPS_INC_H

#include "TYPES.h"
#include "globals.h"
#include "SMODEL.h"
#include <STDDEF.H>
#include <LIBGTE.H>

struct Texture;

/** Projects a model's ellipsoid onto a receiving plane as a shadow quad. */
void M3dElips_RenderShadow(
    SModel *pModel, MATRIX *pTransform, CSVector *pNormal,
    CVector *pPoint, SVECTOR *pLightVec, CVECTOR rgb);

/** Renders a camera-facing quad around a transformed model ellipsoid. */
void M3dElips_RenderEllipsoid(
    SModel *pModel, MATRIX *pTransform, Uint32 Rgb, Sint32 Scale,
    Sint32 OTPushback, Texture *pTex);

/**
 * Smallest light-vector and plane-normal dot product at which
 * M3dElips_RenderShadow still draws a shadow.
 */
extern Sint32 M3dElips_MinDotProd;

#endif // M3DELIPS_INC_H
