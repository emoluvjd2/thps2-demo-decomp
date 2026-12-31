#ifndef THPS2_M3DFACE_H
#define THPS2_M3DFACE_H

#include "TYPES.h"
#include "FACETEXTURE.h"
#include <LIBGTE.H>

/** The packed face list starts immediately after the model's normals. */
#define M3dFace_First(normals, normalCount) ((Uint32 *)((normals) + (normalCount)))

/** Word offsets within one packed polygon. All faces share the first four. */
enum {
    CFACE_FLAGS,
    CFACE_VERTEXNUMS,
    CFACE_COLOUR,
    CFACE_NORMAL,

    // Textured faces carry a texture reference and two pairs of UVs.
    CFACE_TEXTURENUM,
    CFACE_UV01,
    CFACE_UV23,

    // Faces with a texture window carry its GPU command after the UVs.
    CFACE_TEXWIN,

    // For inline textures the loader repacks the first two UVs with the
    // palette and page. The last pair stays together in the same word.
    CFACE_UV0CLUT = CFACE_TEXTURENUM,
    CFACE_UV1TPAGE = CFACE_UV01
};

/** Rendering flags in the first halfword of a face. */
enum {
    FACEFLAGS_TEXTURED = 0x01,
    FACEFLAGS_RELATIVEUVS = 0x02,
    FACEFLAGS_PACKEDTEXTURE = FACEFLAGS_TEXTURED | FACEFLAGS_RELATIVEUVS,
    FACEFLAGS_LIT = 0x04,
    FACEFLAGS_GOURAUD = 0x08,
    FACEFLAGS_GOURAUDLIT = FACEFLAGS_LIT | FACEFLAGS_GOURAUD,
    FACEFLAGS_TRIANGLE = 0x10,
    FACEFLAGS_TILED = 0x20,
    FACEFLAGS_VERTEXCOLOURS = 0x800,
    FACEFLAGS_SUBDIVIDABLE = 0x1000
};

/** The editor toggles these transparency bits on faces that use either one. */
enum {
    FACEFLAGS_TRANSPARENT = 0x40,
    FACEFLAGS_TRANSRATELO = 0x80,
    FACEFLAGS_TRANSRATEHI = 0x100,
    FACEFLAGS_TRANSRATE = FACEFLAGS_TRANSRATELO | FACEFLAGS_TRANSRATEHI,
    FACEFLAGS_TRANSPARENCY = FACEFLAGS_TRANSPARENT | FACEFLAGS_TRANSRATELO
};

/** Ordering-table depth biases selected by the polygon renderer. */
enum { FACEFLAGS_PRIORITYPUSH = 0x2000, FACEFLAGS_PRIORITYPUSH2 = 0x4000 };

/** Size of a face in words. The high halfword of its first word holds it in bytes. */
#define FACELEN(header) ((header) >> 18)

/**
 * Common four-word prefix of a packed PSX face. The loader converts the
 * normal index to a byte offset and repeats the third index on triangles.
 */
struct SFace
{
    Uint16 Flags;
    Uint16 bytes;
    Uint8 vertexIndices[4];
    Uint32 color;
    Uint16 normal;
    Uint16 surfaceFlags;
};

/** Read or change the first four words of a face. */
#define M3dFace_Header(face) (*(SFace *)(face))

/** A textured face has three texture words before any optional payload. */
struct M3dTexturedFace
{
    SFace header;
    UTex texture;
};

/** Read or update a model face with a texture payload. */
#define M3dFace_TexturedPacket(face) (*(M3dTexturedFace *)(face))

/** Gouraud faces store four corner intensities in place of flat RGB. */
#define M3dFace_Intensities(header) ((Uint8 *)&(header).color)

/** The loader shifts the normal index left by three in the low halfword. */
#define M3dFace_NormalIndex(header) ((header).normal >> 3)

/** Surface flags occupy the high half of the fourth face word. */
enum {
    FU_NONCOLLIDABLE = 1,
    FU_TRIGGERZONE = 2,
    /** The search for a ceiling above the skater goes on through it. */
    FU_NOCEILING = 4,
    FU_SHATTERABLE = 8,
    FU_CAMCOLLIDE = 1 << 4,
    FU_BADDYCOLLIDE = 1 << 5,
    /** On a face that the skater rides on, the same bit makes his jump stick to invisible faces. */
    FU_STICKTOTAGGED = FU_BADDYCOLLIDE,
    FU_BULLETSMISS = 1 << 6,
    FU_NONWALLRIDE = 1 << 7,
    FU_NONSKATEABLE = 1 << 8,
    // The kind of ground, for the sounds and the dust of the skater.
    FU_TERRAINSHIFT = 9,
    FU_TERRAIN = 0xf << FU_TERRAINSHIFT
};

/**
 * Kinds of ground, in the bits FU_TERRAIN of a face. They set the sounds and the dust.
 * The names are a best guess. 10 and 11 are on all sorts of surfaces and have no name:
 * 10 sounds like metal when he lands on it, and 11 like concrete when he rolls on it.
 */
enum {
    ConcreteTerrain = 0,   // Also every face without a kind of its own.
    TileTerrain = 1,       // Floor tiles.
    WoodTerrain = 2,       // Boards and plywood.
    DirtTerrain = 3,       // Earth. It slows a skater down, as do grass and water.
    AsphaltTerrain = 4,    // Streets.
    GrassTerrain = 5,      // Grass.
    WaterTerrain = 6,      // Water.
    FenceTerrain = 7,      // Chain-link fences.
    BrickTerrain = 8,      // Brick walls and paving.
    SmackMetalTerrain = 9, // Metal posts and beams that he bumps into.
    MetalTerrain = 12,     // Metal plates and grates.
    RoughTerrain = 13,     // Worn, rough ground.
    GravelTerrain = 14,    // Gravel and cracked ground.
    SidewalkTerrain = 15   // Slabs of a sidewalk.
};

/** Return the surface flags without the normal index in the low halfword. */
#define M3dFace_SurfaceFlags(face) ((face)[CFACE_NORMAL] >> 16)

#endif // THPS2_M3DFACE_H
