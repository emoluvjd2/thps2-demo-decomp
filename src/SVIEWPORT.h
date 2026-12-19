#ifndef SVIEWPORT_INC_H
#define SVIEWPORT_INC_H

/** Render viewport bounds and projection parameters. */
struct SViewport {
    unsigned short xR;
    unsigned short yB;
    unsigned short xL;
    unsigned short yT;
    unsigned short Hither;
    unsigned short Yon;
    unsigned short TanHalf;
    unsigned short Zoom;
    unsigned short xC;
    unsigned short yC;
};

/** Viewport selected for the active render pass. */
extern SViewport *pCurrentViewport;

#endif // SVIEWPORT_INC_H
