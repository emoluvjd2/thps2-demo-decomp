#ifndef TEXTEFFECT_INC_H
#define TEXTEFFECT_INC_H

#include "TYPES.h"
#include "CCLASS.h"

struct Font;

/** Base state and non-pure operations shared by all font text effects. */
struct TextEffect : CClass {
    s32 mEnabled;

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
    virtual void getScreenPos(s32 *pX, s32 *pY);

    /** Apply the effect's color adjustment. */
    virtual void getColor(u8 *pR, u8 *pG,
                          u8 *pB);

    /** Report whether the effect has finished. */
    virtual s32 handleComplete() = 0;

    /** Run the effect after drawing one character. */
    virtual void PostEffect(s32 oldX, s32 oldY, s32 screenX, s32 screenY);

    /** Disable the effect. */
    void disable();
};

#endif // TEXTEFFECT_INC_H
