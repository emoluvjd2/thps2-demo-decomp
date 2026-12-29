// M3DELIPS.cpp -- Shadows and glows drawn as the ellipsoid around a model.

#include "TYPES.h"
#include "M3DELIPS.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "DBAPI.h"
#include "MAIN.h"
#include "MODELBOUNDS.h"
#include <INLINE_C.H>
#include "gte_extensions.h"
#include "SCAMERA.h"
#include "M3D.h"
#include "TEXTURE.h"
#include "CURRENTCAMERA.h"
#include "PROJECTEDVERTICES.h"
#include "BIT.h"

#include "M3DMATHS.h"
#include "GPUCODES.h"
#include "IMAGEBASE.h"

/** Least cosine between a light and the ground's normal that still gives a shadow. */
Sint32 M3dElips_MinDotProd = 1024;

// The math routines take matrix storage as unsigned 16-bit words.
#define M3dElips_MatrixWords(matrix) ((Uint16 *)(matrix))
#define M3dElips_VectorComponents(vector) ((Vec *)(vector))

/** Copy four projected vertices to the corners of a quad, X and Y of each in one word. */
#define M3dElips_CopyXY4(quad, vertices)                \
    {                                                   \
        Uint32 t0 = PACKED_WORD((vertices)[0].X, 0);    \
        Uint32 t1 = PACKED_WORD((vertices)[1].X, 0);    \
        Uint32 t2 = PACKED_WORD((vertices)[2].X, 0);    \
        Uint32 t3 = PACKED_WORD((vertices)[3].X, 0);    \
        *(Uint32 *)&(quad)->x0 = t0;                    \
        *(Uint32 *)&(quad)->x1 = t1;                    \
        *(Uint32 *)&(quad)->x2 = t2;                    \
        *(Uint32 *)&(quad)->x3 = t3;                    \
    }

/**
 * Projects an ellipsoid along the supplied light vector onto a plane, builds
 * its camera-space bounding quad, and inserts the textured shadow primitive
 * into the ordering table.  Nothing is drawn when the light meets the plane
 * below M3dElips_MinDotProd, when the ellipsoid center is behind the plane, or
 * when the primitive buffer is full.  The ellipsoid is a quarter larger than the
 * bounding box, and three eighths in height.
 *
 * @param pModel Model whose bounding box defines the shadow ellipsoid.
 * @param pTransform Model-to-world transform.
 * @param pNormal Plane normal.
 * @param pPoint Point on the receiving plane.
 * @param pLightVec Direction along which the ellipsoid is projected.
 * @param rgb Primitive color.
 */
void M3dElips_RenderShadow(
    SModel *pModel, MATRIX *pTransform, CSVector *pNormal,
    CVector *pPoint, SVECTOR *pLightVec, CVECTOR rgb) {
    Sint16 a;
    Sint16 b;
    Sint16 c;
    Sint16 d;
    Sint16 Mag_d_m;
    Sint32 d12;
    Sint32 k;
    Sint32 n_dot_l;
    Sint16 R[3][3];
    Sint16 RT[3][3];
    Sint16 d_Ainv[3][3];
    Sint16 M[3][3];
    Vec t;
    Vec v;
    Vec d_m;
    Vec Scaled_q;
    Vec e;
    Vec f;
    Vec DotProds;
    Vec Centre;
    Vec e_Proj;
    Vec f_Proj;
    Vec Vertex;
    CVector d_m_Squared;
    POLY_FT4 *pQuad;
    Uint32 OTPos;
    Sint32 t1;
    Sint32 t2;
    Sint32 t3;

    Sint16 xmax = Model_Bounds(pModel)->xmax;
    Sint16 xmin = Model_Bounds(pModel)->xmin;
    Sint16 ymax = Model_Bounds(pModel)->ymax;
    Sint16 ymin = Model_Bounds(pModel)->ymin;
    Sint16 zmax = Model_Bounds(pModel)->zmax;
    Sint16 zmin = Model_Bounds(pModel)->zmin;

    a = ((xmax - xmin) >> 1) * 5 >> 2;
    b = ((ymax - ymin) >> 1) * 11 >> 3;
    c = ((zmax - zmin) >> 1) * 5 >> 2;

    Centre.vx = (xmax + xmin) >> 1;
    Centre.vy = (ymax + ymin) >> 1;
    Centre.vz = (zmax + zmin) >> 1;

    gte_ldsv(&Centre);
    M3dMaths_TransformLastVec(M3dElips_MatrixWords(pTransform));
    gte_stsv(&t);

    t.vx += pTransform->t[0];
    t.vy += pTransform->t[1];
    t.vz += pTransform->t[2];
    d = (a + b + c) / 3;

    M3dMaths_CopyMat(
        M3dElips_MatrixWords(pTransform), M3dElips_MatrixWords(R));
    M3dMaths_TransposeMat(
        M3dElips_MatrixWords(R), M3dElips_MatrixWords(RT));
    M3dMaths_ZeroMat(M3dElips_MatrixWords(d_Ainv));

    d12 = d << FRACBITS;
    d_Ainv[0][0] = d12 / a;
    d_Ainv[1][1] = d12 / b;
    d_Ainv[2][2] = d12 / c;

    gte_ldsv(pLightVec);
    M3dMaths_TransformLastVec(M3dElips_MatrixWords(RT));
    M3dMaths_NormaliseLastVec();
    M3dMaths_TransformLastVec(M3dElips_MatrixWords(d_Ainv));
    gte_stsv(&d_m);
    Mag_d_m = M3dMaths_LastVecMagnitude();
    gte_stlvnl(&d_m_Squared);

    v.vz = 0;
    v.vy = 0;
    v.vx = 0;
    if ((d_m_Squared.vx <= d_m_Squared.vy) &&
        (d_m_Squared.vx <= d_m_Squared.vz)) {
        v.vx = ONE;
    } else if ((d_m_Squared.vy <= d_m_Squared.vx) &&
               (d_m_Squared.vy <= d_m_Squared.vz)) {
        v.vy = ONE;
    } else {
        v.vz = ONE;
    }

    gte_ldsv(&d_m);
    M3dMaths_CrossWithLastVec12(&v);
    gte_stsv(&Scaled_q);
    M3dMaths_NormaliseLastVec();

    k = (((((a * b) / d) * c) * Mag_d_m) / d) >> FRACBITS;

    M3dMaths_TransformLastVec(M3dElips_MatrixWords(d_Ainv));
    M3dMaths_TransformLastVec(M3dElips_MatrixWords(R));
    M3dMaths_CrossWithLastVec12(M3dElips_VectorComponents(pLightVec));
    M3dMaths_ScaleLastVec12(k);
    gte_stsv(&e);

    gte_ldsv(&d_m);
    M3dMaths_CrossWithLastVec12(&Scaled_q);
    M3dMaths_NormaliseLastVec();
    M3dMaths_TransformLastVec(M3dElips_MatrixWords(d_Ainv));
    M3dMaths_TransformLastVec(M3dElips_MatrixWords(R));
    M3dMaths_CrossWithLastVec12(M3dElips_VectorComponents(pLightVec));
    M3dMaths_ScaleLastVec12(k);
    gte_stsv(&f);

    gte_ldv0(pNormal);
    // The light stands in for the first row of a matrix, whose product with the normal
    // is the only one used. The other rows are the lights after it in the skater's array
    // of four.
    M3dMaths_TransformVec0(M3dElips_MatrixWords(pLightVec));
    gte_stlvnl0(&n_dot_l);
    if (n_dot_l < M3dElips_MinDotProd) {
        return;
    }

    M[0][0] = (pPoint->vx >> FRACBITS) - t.vx;
    M[0][1] = (pPoint->vy >> FRACBITS) - t.vy;
    M[0][2] = (pPoint->vz >> FRACBITS) - t.vz;
    M[1][0] = e.vx;
    M[1][1] = e.vy;
    M[1][2] = e.vz;
    M[2][0] = f.vx;
    M[2][1] = f.vy;
    M[2][2] = f.vz;

    M3dMaths_TransformVec0(M3dElips_MatrixWords(M));
    gte_stsv(&DotProds);
    if (DotProds.vx > 0) {
        return;
    }

    t.vx -= pCurrentCamera->Position.vx;
    t.vy -= pCurrentCamera->Position.vy;
    t.vz -= pCurrentCamera->Position.vz;

    gte_ldsv(pLightVec);
    M3dMaths_AddScaledLastVec12(&t, (DotProds.vx << FRACBITS) / n_dot_l);
    gte_stsv(&Centre);

    gte_ldsv(pLightVec);
    M3dMaths_AddScaledLastVec12(&e, -(DotProds.vy << FRACBITS) / n_dot_l);
    gte_stsv(&e_Proj);

    gte_ldsv(pLightVec);
    M3dMaths_AddScaledLastVec12(&f, -(DotProds.vz << FRACBITS) / n_dot_l);
    gte_stsv(&f_Proj);

    gte_SetRotMatrix(&pCurrentCamera->View);
    m3d_ZeroTransVector();

    t1 = Centre.vx - e_Proj.vx - f_Proj.vx;
    t2 = Centre.vy - e_Proj.vy - f_Proj.vy;
    t3 = Centre.vz - e_Proj.vz - f_Proj.vz;
    gte_ldvxy0((t2 << 16) + (t1 & 0xffff));
    gte_ldvz0(t3);

    t1 = Centre.vx + e_Proj.vx - f_Proj.vx;
    t2 = Centre.vy + e_Proj.vy - f_Proj.vy;
    t3 = Centre.vz + e_Proj.vz - f_Proj.vz;
    gte_ldvxy1((t2 << 16) + (t1 & 0xffff));
    gte_ldvz1(t3);

    t1 = Centre.vx - e_Proj.vx + f_Proj.vx;
    t2 = Centre.vy - e_Proj.vy + f_Proj.vy;
    t3 = Centre.vz - e_Proj.vz + f_Proj.vz;
    gte_ldvxy2((t2 << 16) + (t1 & 0xffff));
    gte_ldvz2(t3);
    gte_rtpt();

    t1 = Centre.vx + e_Proj.vx + f_Proj.vx;
    t2 = Centre.vy + e_Proj.vy + f_Proj.vy;
    t3 = Centre.vz + e_Proj.vz + f_Proj.vz;
    gte_stsxy0(&ProjectedVertices[0]);
    gte_stsxy1(&ProjectedVertices[1]);
    gte_stsxy2(&ProjectedVertices[2]);

    gte_ldvxy0((t2 << 16) + (t1 & 0xffff));
    gte_ldvz0(t3);
    gte_rtps();
    gte_stsxy2(&ProjectedVertices[3]);
    gte_avsz4();
    gte_stotz(&OTPos);

    if (OTPos >= OTSIZE) {
        OTPos = OTSIZE - 1;
    }

    pQuad = (POLY_FT4 *)pPoly;
    pPoly = (Uint32 *)(pQuad + 1);
    if ((Uint8 *)pPoly > PolyBufferEnd) {
        pPoly = (Uint32 *)pQuad;
        return;
    }

    // A textured quad, drawn half transparent, in the shadow's color.
    *(Uint32 *)&pQuad->r0 = (PACKED_WORD(rgb.r, 0) & RGBMask) |
        ((PolyFT4Code | SemiTransparentCode) << 24);
    setlen(pQuad, 9);

    M3dElips_CopyXY4(pQuad, ProjectedVertices);

    setUV4(pQuad,
           pShadowTexture->u0, pShadowTexture->v0,
           pShadowTexture->u1 - 1, pShadowTexture->v1,
           pShadowTexture->u2, pShadowTexture->v2 - 1,
           pShadowTexture->u3 - 1, pShadowTexture->v3 - 1);
    pQuad->clut = pShadowTexture->clut;

    pQuad->tpage = (pShadowTexture->tpage & ~BlendMask) | getTPage(Texture4Bit, TransSubtract, 0, 0);
    addPrim(CurrentOrderingTable + OTPos, pQuad);
}

/**
 * Draws a semi-transparent textured quad, facing the camera, that bounds a
 * model's ellipsoid.  The quad's axes are found in the ellipsoid's unit-sphere
 * space and transformed back into world space, and its corners are projected
 * through the GTE and added to the ordering table at their average depth plus
 * OTPushback.  Nothing is drawn when the primitive buffer is full.
 *
 * @param pModel Model whose bounding box defines the ellipsoid.
 * @param pTransform Model-to-world transform.
 * @param Rgb Packed 24-bit primitive color.
 * @param Scale Scale of the box half-extents; ONE is the size of the box.
 * @param OTPushback Ordering-table depth adjustment.
 * @param pTex Texture applied to the generated quad.
 */
void M3dElips_RenderEllipsoid(
    SModel *pModel, MATRIX *pTransform, Uint32 Rgb, Sint32 Scale,
    Sint32 OTPushback, Texture *pTex) {
    Sint16 a;
    Sint16 b;
    Sint16 c;
    Sint16 d;
    Sint16 Mag_d_m;
    Sint32 d12;
    Sint32 k;
    Sint16 R[3][3];
    Sint16 RT[3][3];
    Sint16 d_Ainv[3][3];
    Vec l;
    Vec t;
    Vec v;
    Vec d_m;
    Vec Scaled_q;
    Vec e;
    Vec f;
    Vec Vertex;
    Vec Centre;
    CVector d_m_Squared;
    POLY_FT4 *pQuad;
    Uint32 OTPos;

    Sint16 xmax = Model_Bounds(pModel)->xmax;
    Sint16 xmin = Model_Bounds(pModel)->xmin;
    Sint16 ymax = Model_Bounds(pModel)->ymax;
    Sint16 ymin = Model_Bounds(pModel)->ymin;
    Sint16 zmax = Model_Bounds(pModel)->zmax;
    Sint16 zmin = Model_Bounds(pModel)->zmin;

    a = ((xmax - xmin) >> 1) * Scale >> FRACBITS;
    b = ((ymax - ymin) >> 1) * Scale >> FRACBITS;
    c = ((zmax - zmin) >> 1) * Scale >> FRACBITS;

    Centre.vx = (xmax + xmin) >> 1;
    Centre.vy = (ymax + ymin) >> 1;
    Centre.vz = (zmax + zmin) >> 1;

    gte_ldsv(&Centre);
    M3dMaths_TransformLastVec(M3dElips_MatrixWords(pTransform));
    gte_stsv(&t);

    t.vx += pTransform->t[0];
    t.vy += pTransform->t[1];
    t.vz += pTransform->t[2];
    t.vx -= pCurrentCamera->Position.vx;
    t.vy -= pCurrentCamera->Position.vy;
    t.vz -= pCurrentCamera->Position.vz;

    gte_ldsv(&t);
    M3dMaths_NormaliseLastVec();
    gte_stsv(&l);

    d = (a + b + c) / 3;

    M3dMaths_CopyMat(
        M3dElips_MatrixWords(pTransform), M3dElips_MatrixWords(R));
    M3dMaths_TransposeMat(
        M3dElips_MatrixWords(R), M3dElips_MatrixWords(RT));
    M3dMaths_ZeroMat(M3dElips_MatrixWords(d_Ainv));

    d12 = d << FRACBITS;
    d_Ainv[0][0] = d12 / a;
    d_Ainv[1][1] = d12 / b;
    d_Ainv[2][2] = d12 / c;

    gte_ldsv(&l);
    M3dMaths_TransformLastVec(M3dElips_MatrixWords(RT));
    M3dMaths_NormaliseLastVec();
    M3dMaths_TransformLastVec(M3dElips_MatrixWords(d_Ainv));
    gte_stsv(&d_m);
    Mag_d_m = M3dMaths_LastVecMagnitude();
    gte_stlvnl(&d_m_Squared);

    v.vz = 0;
    v.vy = 0;
    v.vx = 0;
    if ((d_m_Squared.vx <= d_m_Squared.vy) &&
        (d_m_Squared.vx <= d_m_Squared.vz)) {
        v.vx = ONE;
    } else if ((d_m_Squared.vy <= d_m_Squared.vx) &&
               (d_m_Squared.vy <= d_m_Squared.vz)) {
        v.vy = ONE;
    } else {
        v.vz = ONE;
    }

    gte_ldsv(&d_m);
    M3dMaths_CrossWithLastVec12(&v);
    gte_stsv(&Scaled_q);
    M3dMaths_NormaliseLastVec();

    k = (((((a * b) / d) * c) * Mag_d_m) / d) >> FRACBITS;

    M3dMaths_TransformLastVec(M3dElips_MatrixWords(d_Ainv));
    M3dMaths_TransformLastVec(M3dElips_MatrixWords(R));
    M3dMaths_CrossWithLastVec12(&l);
    M3dMaths_ScaleLastVec12(k);
    gte_stsv(&e);

    gte_ldsv(&d_m);
    M3dMaths_CrossWithLastVec12(&Scaled_q);
    M3dMaths_NormaliseLastVec();
    M3dMaths_TransformLastVec(M3dElips_MatrixWords(d_Ainv));
    M3dMaths_TransformLastVec(M3dElips_MatrixWords(R));
    M3dMaths_CrossWithLastVec12(&l);
    M3dMaths_ScaleLastVec12(k);
    gte_stsv(&f);

    gte_SetRotMatrix(&pCurrentCamera->View);
    m3d_ZeroTransVector();

    Vertex.vx = t.vx - e.vx - f.vx;
    Vertex.vy = t.vy - e.vy - f.vy;
    Vertex.vz = t.vz - e.vz - f.vz;
    gte_ldv0(&Vertex);

    Vertex.vx = t.vx + e.vx - f.vx;
    Vertex.vy = t.vy + e.vy - f.vy;
    Vertex.vz = t.vz + e.vz - f.vz;
    gte_ldv1(&Vertex);

    Vertex.vx = t.vx - e.vx + f.vx;
    Vertex.vy = t.vy - e.vy + f.vy;
    Vertex.vz = t.vz - e.vz + f.vz;
    gte_ldv2(&Vertex);
    gte_rtpt();

    Vertex.vx = t.vx + e.vx + f.vx;
    Vertex.vy = t.vy + e.vy + f.vy;
    Vertex.vz = t.vz + e.vz + f.vz;
    gte_stsxy0(&ProjectedVertices[0]);
    gte_stsxy1(&ProjectedVertices[1]);
    gte_stsxy2(&ProjectedVertices[2]);

    gte_ldv0(&Vertex);
    gte_rtps();
    gte_stsxy2(&ProjectedVertices[3]);
    gte_avsz4();
    gte_stotz(&OTPos);

    OTPos += OTPushback;
    if (OTPos >= OTSIZE) {
        OTPos = OTSIZE - 1;
    }

    pQuad = (POLY_FT4 *)pPoly;
    pPoly = (Uint32 *)(pQuad + 1);
    if ((Uint8 *)pPoly > PolyBufferEnd) {
        pPoly = (Uint32 *)pQuad;
    } else {
        *(Uint32 *)&pQuad->r0 = Rgb;
        setPolyFT4(pQuad);
        setSemiTrans(pQuad, 1);

        setXY4(pQuad,
               ProjectedVertices[0].X, ProjectedVertices[0].Y,
               ProjectedVertices[1].X, ProjectedVertices[1].Y,
               ProjectedVertices[2].X, ProjectedVertices[2].Y,
               ProjectedVertices[3].X, ProjectedVertices[3].Y);

        setUV4(pQuad,
               pTex->u0, pTex->v0,
               pTex->u1 - 1, pTex->v1,
               pTex->u2, pTex->v2 - 1,
               pTex->u3 - 1, pTex->v3 - 1);
        pQuad->clut = pTex->clut;
        pQuad->tpage = (pTex->tpage & ~BlendMask) | getTPage(Texture4Bit, TransAdd, 0, 0);

        addPrim(
            CurrentOrderingTable + OTPos, pQuad);
    }
}
