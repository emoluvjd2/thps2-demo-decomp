// Texture fields shared by effects, fonts and the panel renderer.
#ifndef QUADTEXTURE_INC_H
#define QUADTEXTURE_INC_H

#include "TYPES.h"
#include "TEXTURE.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <MEMORY.H>

/**
 * Read the three packed texture words used by a textured quad.
 * The first two include the palette and texture page. The third contains
 * both remaining UV pairs. The GPU packet also needs UV3 at its own vertex.
 */
static inline void ReadQuadTextureWords(const Texture *stored, Uint32 &uv0,
                                        Uint32 &uv1, Uint32 &uv2)
{
    memcpy(&uv0, &stored->u0, sizeof(uv0));
    memcpy(&uv1, &stored->u1, sizeof(uv1));
    memcpy(&uv2, &stored->u2, sizeof(uv2));
}

/** Read the two bytes of UV3 as a packed little-endian pair. */
static inline Uint16 ReadLastTextureUV(const Texture *texture)
{
    Uint32 pair = 0;
    memcpy(&pair, &texture->u3, sizeof(Uint16));
    return pair;
}

/**
 * UV2 copies both bottom pairs into one word, including pad1. UV3 also
 * needs its own two bytes at the last vertex. Leave pad2 untouched.
 */
static inline void WriteBottomUV(POLY_FT4 *packet, Uint32 uv2, Uint32 uv3)
{
    memcpy(&packet->u2, &uv2, sizeof(uv2));
    memcpy(&packet->u3, &uv3, sizeof(Uint16));
}

/** Copy the texture coordinates, palette and texture page to a quad. */
static inline void SetQuadTexture(POLY_FT4 *packet, const Texture *stored)
{
    Uint32 foo1, foo2, foo3;
    Uint16 foo4;
    ReadQuadTextureWords(stored, foo1, foo2, foo3);
    foo4 = ReadLastTextureUV(stored);
    memcpy(&packet->u0, &foo1, sizeof(foo1));
    memcpy(&packet->u1, &foo2, sizeof(foo2));
    WriteBottomUV(packet, foo3, foo4);
}

#endif // QUADTEXTURE_INC_H
