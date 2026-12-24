#ifndef THPS2_M3DFACE_H
#define THPS2_M3DFACE_H

#include "TYPES.h"
#include "FACETEXTURE.h"
#include <LIBGTE.H>

/** The packed face list starts immediately after the model's normals. */
static inline Uint32 *M3dFace_First(SVECTOR *normals, Sint32 normalCount)
{
    return (Uint32 *)(normals + normalCount);
}

/** Word offsets within one packed polygon. All faces share the first four. */
enum {
    M3dFace_HeaderWord,
    M3dFace_VertexWord,
    M3dFace_ColorWord,
    M3dFace_NormalAndFlagsWord,

    // Textured faces carry a texture reference and two pairs of UVs.
    M3dFace_TextureWord,
    M3dFace_UV01Word,
    M3dFace_UV23Word,

    // Faces with a texture window carry its GPU command after the UVs.
    M3dFace_TextureWindowWord,

    // For inline textures the loader repacks the first two UVs with the
    // palette and page. The last pair stays together in the same word.
    M3dFace_UV0ClutWord = M3dFace_TextureWord,
    M3dFace_UV1TPageWord = M3dFace_UV01Word
};

/** Rendering flags in the first halfword of a face. */
enum {
    M3dFace_Textured = 0x01,
    M3dFace_InlineTexture = 0x02,
    M3dFace_PackedTexture = M3dFace_Textured | M3dFace_InlineTexture,
    M3dFace_Lit = 0x04,
    // Together with lighting, bit 3 selects per-vertex shading.
    M3dFace_GouraudLighting = M3dFace_Lit | 0x08,
    M3dFace_Triangle = 0x10,
    M3dFace_TextureWindow = 0x20,
    M3dFace_Gouraud = 0x800,
    M3dFace_EnvironmentMapped = 0x1000
};

/** The editor toggles these transparency bits on faces that use either one. */
enum {
    M3dFace_SemiTransparent = 0x40,
    M3dFace_STP = 0x80,
    M3dFace_BlendModeHigh = 0x100,
    M3dFace_BlendModeMask = M3dFace_STP | M3dFace_BlendModeHigh,
    M3dFace_TransparencyMask = M3dFace_SemiTransparent | M3dFace_STP
};

/** Ordering-table depth biases selected by the polygon renderer. */
enum {
    M3dFace_Pushback = 0x2000,
    M3dFace_Pushback2 = 0x4000
};

/** The high halfword is the face size in bytes with two low bits reserved. */
static inline Uint32 M3dFace_Words(Uint32 header)
{
    return header >> 18;
}

/**
 * Common four-word prefix of a packed PSX face. The loader converts the
 * normal index to a byte offset and repeats the third index on triangles.
 */
struct M3dFaceHeader
{
    Uint16 flags;
    Uint16 bytes;
    Uint8 vertexIndices[4];
    Uint32 color;
    Uint16 normal;
    Uint16 surfaceFlags;
};

/** Read a face in a serialized model or the loaded word stream. */
static inline const M3dFaceHeader &M3dFace_Header(const void *face)
{
    return *(const M3dFaceHeader *)face;
}

/** Access a mutable face during model preparation and editing. */
static inline M3dFaceHeader &M3dFace_Header(void *face)
{
    return *(M3dFaceHeader *)face;
}

/** A textured face has three texture words before any optional payload. */
struct M3dTexturedFace
{
    M3dFaceHeader header;
    UTex texture;
};

/** Read or update a model face with a texture payload. */
static inline M3dTexturedFace &M3dFace_TexturedPacket(void *face)
{
    return *(M3dTexturedFace *)face;
}

/** Gouraud faces store four corner intensities in place of flat RGB. */
static inline Uint8 *M3dFace_Intensities(M3dFaceHeader &face)
{
    return (Uint8 *)&face.color;
}

/** Close a loaded triangle by repeating its last corner in the fourth slot. */
static inline void M3dFace_CloseTriangle(Uint32 *face)
{
    M3dFaceHeader &header = M3dFace_Header(face);
    header.vertexIndices[3] = header.vertexIndices[2];
}

/** The loader shifts the normal index left by three in the low halfword. */
static inline Sint32 M3dFace_NormalIndex(const M3dFaceHeader &header)
{
    return header.normal / sizeof(SVECTOR);
}

/** Surface flags occupy the high half of the fourth face word. */
enum {
    M3dFace_NonSolid = 1,
    M3dFace_Trigger = 2,
    M3dFace_Shatterable = 8,
    M3dFace_CameraCollision = 1 << 4,
    M3dFace_BaddyOnly = 1 << 5,
    M3dFace_SightExclusion = 1 << 6
};

/** Return the surface flags without the normal index in the low halfword. */
static inline Uint32 M3dFace_SurfaceFlags(const Uint32 *face)
{
    return face[M3dFace_NormalAndFlagsWord] >> 16;
}

#endif // THPS2_M3DFACE_H
