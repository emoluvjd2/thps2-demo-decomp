#ifndef TEXTEFFECT_INC_H
#define TEXTEFFECT_INC_H

#include "globals.h"

struct Font;

/** Base state and non-pure operations shared by all font text effects. */
struct TextEffect : CClass {
    int mEnabled;

    /** Construct a disabled text effect. */
    TextEffect();

    /** Destroy the effect. */
    virtual ~TextEffect();

    /** Attach an enabled effect to a font. */
    virtual void bind(Font *pFont);

    /** Detach an enabled effect from a font. */
    virtual void unbind(Font *pFont);

    /** Start the effect. */
    virtual void init() = 0;

    /** Advance the effect by one frame. */
    virtual void update() = 0;

    /** Apply the effect's screen-position adjustment. */
    virtual void getScreenPos(int *pX, int *pY);

    /** Apply the effect's color adjustment. */
    virtual void getColor(unsigned char *pR, unsigned char *pG,
                          unsigned char *pB);

    /** Report whether the effect has finished. */
    virtual int handleComplete() = 0;

    /** Run the effect after drawing one character. */
    virtual void PostEffect(int oldX, int oldY, int screenX, int screenY);

    /** Disable the effect. */
    void disable();
};

#endif // TEXTEFFECT_INC_H
