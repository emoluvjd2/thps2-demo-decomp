// A turning model on one of the front end's screens.
#ifndef M3DSCREENELEMENT_INC_H
#define M3DSCREENELEMENT_INC_H

#include "TYPES.h"
#include "SCREENTOOLS.h"

class CItem;
struct CSuper;
struct SCamera;
struct SLight;
struct SViewport;

/** A turning model. */
struct M3dScreenElement : ScreenElement
{
    /** Load a model from a file and place it in front of a camera. */
    M3dScreenElement(char *pName, SCamera *pCamera, SViewport *pViewport, SLight *pLight, Sint32 x, Sint32 y, Sint32 z);
    /** Throw the model away. */
    ~M3dScreenElement();
    /** Turn the model. */
    void update();
    /** Draw the model unless it is hidden or still waiting. */
    void draw(Sint32 x, Sint32 y);

    /** Turn in each frame of a model without animation. */
    Sint32 mTurnSpeed;
    /** The model: one of these is used. */
    CItem *mpItem;
    CSuper *mpSuper;
    Sint32 mRegion;
    SCamera *mpCamera;
    SViewport *mpViewport;
};

#endif // M3DSCREENELEMENT_INC_H
