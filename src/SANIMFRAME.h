#ifndef SANIMFRAME_INC_H
#define SANIMFRAME_INC_H

struct Texture;

/** One frame in a PSX sprite animation. */
struct SAnimFrame {
    signed char OffX;
    signed char OffY;
    unsigned char Width;
    unsigned char Height;
    struct Texture *pTexture;
};

#endif // SANIMFRAME_INC_H
