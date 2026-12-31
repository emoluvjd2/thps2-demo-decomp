#include "TYPES.h"
#include "globals.h"
#include "CITEM.h"
#include "CSUPER.h"
#include "CBRUCE.h"

#ifndef THPS2_CBADDY_H
#define THPS2_CBADDY_H

struct CGPolyLine;
struct CSmokeJet;

/** Script commands of a baddy. */
enum {
    C_DONE = 0x4100,
    C_GOTO = 0x4101,
    C_GOTO_BREAK = 0x4102,
    C_LABEL = 0x4104,
    C_READ_LABELS = 0x4105,
    C_SET_SCRIPT_NODE = 0x4106,
    C_BREAK = 0x4107,
    C_ADD = 0x4110,
    C_SUB = 0x4111,
    C_IF_GT = 0x4112,
    C_IF_LT = 0x4113,
    C_IF_EQ = 0x4114,
    C_IF_FLAG_SET = 0x4115,
    C_IF_FLAG_CLEAR = 0x4116,
    C_ENDIF = 0x4120,
    C_SET_CAREER_FLAG = 0x4121,
    C_IF_CAREER_FLAG = 0x4122,
    C_IF_CAREER_GOAL = 0x4123,
    C_INIT_ITEM = 0x4200,
    C_CYCLE_ANIM = 0x4201,
    C_RUN_ANIM = 0x4202,
    C_DISPLAY_ON = 0x4203,
    C_DISPLAY_OFF = 0x4204,
    C_DIE_QUIETLY = 0x4205,
    C_ZERO_VELOCITY = 0x4226,
    C_FOLLOW_COMPLEX_SURFACE = 0x4227,
    C_DO_PATTERN = 0x4240,
    C_WAIT = 0x4280,
    C_WAIT_FOR_SIGNAL = 0x4281,
    C_PLAY_SFX = 0x4290,
    C_PLAY_POSITIONAL_SFX = 0x4291,
    C_SPARK = 0x4292,
    C_SET_FMV_CHECKSUM = 0x4293,
    C_START_FMV = 0x4294,
    C_MIDI_FADE_IN = 0x4296,
    C_MIDI_FADE_OUT = 0x4297,
    C_SHAKE_CAMERA = 0x4298,
    C_SET_FMV_TRACK = 0x4299,
    C_EXPLODE_NODE = 0x429A,
    C_SMOKEJET_ON = 0x429B,
    C_FLASH_SCREEN = 0x429C,
    C_START_FRAMEBUFFER_FMV = 0x429D,
    C_SET_WATER_LEVEL = 0x429E,
    C_SMOKEJET_OFF = 0x429F,
    C_MAKE_POWERUP = 0x42A0,
    C_FIREJET_ON = 0x42A1,
    C_SET_WATER_DAMAGE = 0x42A2,
    C_EXPLODE = 0x42A6,
    C_TEXT_MESSAGE = 0x42B0,
    C_SEND_SIGNAL_TO_LINKS = 0x42B1,
    C_SEND_PULSE_TO_LINKS = 0x42B2,
    C_SEND_SIGNAL_TO_NODE = 0x42B3,
    C_SEND_PULSE_TO_NODE = 0x42B4,
    C_GOALCOUNTER = 0x42C0,
    C_MAKE_RAIN = 0x4503,
    C_SMOKEJET_EXTRA = 0x4504,
    C_SNAP_TO_BRUCE = 0x4506,
    C_PLAY_LOOPING_SFX = 0x4507,
    C_PLAY_LOOPING_POSITIONAL_SFX = 0x4508,
    C_STOP_LOOPING_SFX = 0x4509,
    C_BUBBLES = 0x4700
};

/** Variables a script can set or read. */
enum {
    V_HEALTH = 0x2100,
    V_COLLISION_RADIUS = 0x2101,
    V_PATTERN = 0x2114,
    V_SUBPATTERN = 0x2115,
    V_REGISTER = 0x2120,
    V_ANIM_SPEED = 0x2121,
    V_GROUND_TO_ORIGIN = 0x2122,
    V_ATTRIBUTE = 0x2125,
    V_RANDOM = 0x2129,
    V_MY_NODE = 0x212A,
    V_LINKED_NODE = 0x212B,
    V_INPUT_SIGNAL = 0x212C,
    V_INPUT_HIT = 0x212D,
    V_VERTICAL_COMPLIANCE = 0x212E,
    V_MODEL_CHECKSUM = 0x212F,
    V_ALLOW_WATER_CLIP = 0x2131,
    V_BRUCE_XZ_DIST = 0x2132,
    V_BRUCE_LINEOFSIGHT = 0x2133,
    V_DEAD_CHECKSUM = 0x2135,
    V_VIDEO_FRAME = 0x2136,
    V_MY_X_POS = 0x2140,
    V_MY_Y_POS = 0x2141,
    V_MY_Z_POS = 0x2142,
    V_BRUCE_X_POS = 0x2150,
    V_BRUCE_Y_POS = 0x2151,
    V_BRUCE_Z_POS = 0x2152
};

/** What kind of word a script word is: a variable, a command, or a number below zero. */
enum { BASE_VARIABLE = 0x2000, BASE_COMMAND = 0x4000, SCRIPT_NEGATIVE_BIT = 0x8000 };

/** Farthest distance a script reads: a greater one would look like a variable. */
enum { MAX_SCRIPT_VALUE = BASE_VARIABLE - 1 };

/** Bits of CBaddy::mSpecificFlags. Only a script can test these two; nothing here makes bubbles. */
enum { GLOBAL_FLAG_FOLLOW_COMPLEX_SURFACE = 1 << 1, SCRIPTONLYBADDY_FLAG_CREATE_BUBBLES = 1 << 8 };

/** Update interval of a looping sound that keeps the volume it started with. */
enum { NoLoopingSoundUpdate = -1 };

/**
 * Base class for scripted environmental actors; the methods are implemented
 * in BADDY.cpp.
 */
struct CBaddy : CSuper
{
    Uint32 mMode;
    Uint8 mDoScript;
    Uint8 mReadHooks;
    Uint8 mApplyGravity;
    Uint8 mHit;
    Uint8 mInputSignal;
    Uint8 mDeathPulseSent;
    Uint8 mComplexSurfaceInterval;
    Uint8 mComplexSurfaceTimer;
    Uint16 mInputFlagsCopy;
    Uint16 mSubType;
    Uint16 mVerticalCompliance;
    Uint32 mSpecificFlags;
    Uint16 *mpScript;
    Uint16 *mpScriptLabel[8];
    Uint16 mBaddyAttributes[6];
    Uint16 *mpWeaponAttributes;
    Uint8 mWeapons;
    Uint8 mAttributesPerWeapon;
    Uint8 mCollisionOn;
    Sint16 mGroundToOrigin;
    Sint16 mOriginToEye;
    Sint16 mRegister[6];
    Uint16 mPattern;
    Uint16 mSubPattern;
    Uint16 mWaitTimer;
    Uint32 mDeadChecksum;
    CVector mTargetPos;
    Uint32 mLoopingSound;
    Sint32 mLoopingSoundUpdate;
    CBruce *mpCreatedByPlayer;

    /** Initialize the common scripted-baddy state. */
    CBaddy();
    /** Consume and resolve the next unsigned script value. */
    Uint16 GetScriptValue();
    /** Begin or resume running the script. */
    void StartScript() { mDoScript = 1; }
    /** Stop running the script. */
    void StopScript() { mDoScript = 0; }
    /** Turn on bits of the flags whose meaning is the type's own. */
    void SpecificFlagsOn(Uint32 flags) { mSpecificFlags |= flags; }
    /** Turn off bits of the flags whose meaning is the type's own. */
    void SpecificFlagsOff(Uint32 flags) { mSpecificFlags &= ~flags; }
    /** Store a value in one of the script's registers. */
    void SetRegister(Uint8 reg, Sint16 value) { mRegister[reg] = value; }
    /** Return the value of one of the script's registers. */
    Sint16 GetRegister(Uint8 reg) { return mRegister[reg]; }
    /** Send this baddy's configured death pulse once. */
    void SendDeathPulse();
    /** Advance the script cursor to the matching endif token. */
    void SkipToEndif();
    /** Execute script commands from the supplied command stream. */
    void ParseScript(Uint16 *p_script);
    /** Enter the scripted baddy's dead state. */
    virtual void Die();
    /** Execute one scripted baddy command. */
    virtual Sint32 ExecuteCommand(Uint16 command);
    /** Store one script-visible baddy variable. */
    virtual void SetVariable(Uint16 variable);
    /** Read one script-visible baddy variable. */
    virtual Sint16 GetVariable(Uint16 variable);
    /** Destroy the baddy. */
    virtual ~CBaddy();
};

/** One rain streak: its velocity and the line drawn for it. */
struct SRainEntry
{
    CVector vel;
    CGPolyLine *p_line;
};

/** Script-only actor extension that owns weather and smoke effects. */
struct CScriptOnlyBaddy : CBaddy
{
    Uint16 mWeatherData;
    SRainEntry *mpWeather;
    CSmokeJet *mpSmokeJet;
    Uint32 mLoopingSound;
    Sint32 mLoopingSoundUpdate;
    Sint32 mLoopingSoundVol;

    /** Initialize a script-only actor from one trigger record. */
    CScriptOnlyBaddy(Sint16 *p_info, Sint32 node_index);
    /** Advance script-only actor state and effects. */
    virtual void AI();
    /** Execute one script-only command. */
    virtual Sint32 ExecuteCommand(Uint16 command);
    /** Assign one script-only variable. */
    virtual void SetVariable(Uint16 variable);
    /** Release the rain and the smoke. */
    virtual ~CScriptOnlyBaddy();
};

#endif // THPS2_CBADDY_H
