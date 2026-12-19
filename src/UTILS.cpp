// Core timing, fixed-point maths, collision-query, and visibility utilities.

#include "UTILS.h"
#include "CVECTOR.h"
#include "CSVECTOR.h"
#include "SFXREVERBTIMER.h"
#include "MAIN.h"
#include "BADDY.h"
#include "MECH.h"
#include "FRONT.h"
#include "M3DZONE.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include "PSXREGION.h"
#include "M3DCOLIJ.h"
#include "CBODY.h"
#include "CFRICTION.h"
#include "CBIT.h"
#include "CNONRENDEREDBIT.h"
#include "CLIGHT.h"
#include "SCAMERA.h"
#include "OB.h"
#include "POWERUP.h"
#include "DB.h"
#include "FADEPAGE.h"
#include <LIBGPU.H>
#include "CBRUCE.h"
#include "RCOSSIN.h"
#include "CAMERASELECTION.h"
#include "ENVIROLIST.h"
#include "BODYLISTS.h"
#include "BIT.h"
#include "MECHLIST.h"
#include "M3DMATHS.h"
#include "SQUAREDLENGTH.h"
#include "SFX.h"
#include "CPOWERUP.h"

/** A full turn spans the 4096 entries in the SDK sine and cosine table. */
enum {
    UtilsFullTurn = 4096,
    UtilsHalfTurn = UtilsFullTurn / 2,
    UtilsQuarterTurn = UtilsFullTurn / 4,
    UtilsAngleMask = UtilsFullTurn - 1
};

/**
 * Look up the sine of a 12-bit angle (4096 units per turn) as a 4.12
 * fixed-point value, where 4096 is 1.0.
 *
 * @param heading Angle reduced to its low 12 bits.
 */
static inline short Utils_Sine(unsigned short heading)
{
    return SinCosTable[heading & UtilsAngleMask].Sin;
}

/**
 * Look up the cosine of a 12-bit angle (4096 units per turn) as a 4.12
 * fixed-point value, where 4096 is 1.0.
 *
 * @param heading Angle reduced to its low 12 bits.
 */
static inline short Utils_Cosine(unsigned short heading)
{
    return SinCosTable[heading & UtilsAngleMask].Cos;
}

// Globals

/** Centres of the three most recent explosions. */
CVector ExplosionCentre[3];

int ExplosionStackIndex = 0;
volatile unsigned int GameFade = 0;
volatile unsigned int Vblanks = 0;
volatile unsigned int Xblanks = 0;
unsigned int LastVblanks = 0;
int DoDisplayDraw = 0;
int DoVblankProcessing = 1;
int VblankUpdateBar = 0;
int ExplosionType[3] = {};
int ExplosionRadius[3] = {};
int ExplosionDamage[3] = {};
int ExplosionPriority[3] = {};


// Random-number generator state.
static int RandSeed;
static int RandA;
static int RandB;

// Functions

/**
 * Advance the fade and the reverb-depth timer on each enabled update.
 * After decrementing GameFade, subtract blue on odd counts and red and
 * green on even counts, including the final update at zero.
 */
void Utils_VblankProcessing(void)
{
    if (GameFade != 0)
    {
        POLY_F4 aPoly;
        DR_TPAGE ptpage;

        enum { FadeChannelStep = 8 };

        GameFade--;
        ptpage.tag = FadePageTag;
        ptpage.code[0] = FadeSubtractiveMode;
        setPolyF4(&aPoly);
        setSemiTrans(&aPoly, 1);
        if ((GameFade & 1) != 0)
        {
            setRGB0(&aPoly, 0, 0, FadeChannelStep);
        }
        else
        {
            setRGB0(&aPoly, FadeChannelStep, FadeChannelStep, 0);
        }

        aPoly.x0 = 0;
        aPoly.x1 = DbScreenWidth;
        aPoly.y0 = 0;
        aPoly.y1 = 0;
        aPoly.x2 = 0;
        aPoly.x3 = DbScreenWidth;
        aPoly.y2 = DbScreenHeight;
        aPoly.y3 = DbScreenHeight;

        DrawSync(0);
        DrawPrim(&ptpage);
        DrawPrim(&aPoly);
        DrawSync(0);
    }

    if (SFX_ReverbDepthSetTimer != 0)
    {
        SFX_ReverbDepthSetTimer--;
        if (SFX_ReverbDepthSetTimer == 0)
        {
            SFX_SetReverbDepth(SFX_REVERB_DELAYED_DEPTH, SFX_REVERB_DELAYED_DEPTH);
        }
    }
}

/**
 * Service display and sound every vertical blank. Vblanks tracks elapsed
 * time while Xblanks advances only when gameplay is running.
 * DoVblankProcessing controls the fade and delayed reverb change
 * independently of the pause and freeze flags.
 */
void MyVSync(void)
{
    Vblanks++;
    Db_Vblank();
    SFX_ProcessingPerFrame();
    if (!GamePaused && !GameFrozen)
    {
        Xblanks++;
    }
    if (DoVblankProcessing)
    {
        Utils_VblankProcessing();
    }
}

/**
 * Busy-wait for a number of vertical blanks.
 *
 * @param Time Number of vblanks to wait.
 */
void Pause(int Time)
{
    const int Until = Vblanks + Time;
    while (Vblanks < unsigned(Until))
    {
    }
}

/**
 * Initialize the evolving linear-congruential random-number state.
 *
 * @param a Initial seed.
 */
void Utils_InitialRand(int a)
{
    RandSeed = a;
    RandA = 0x12B9B0A1;
    RandB = 0x0AA2FB3F;
}

/**
 * Return a pseudo-random value scaled by an exclusive upper bound.
 *
 * @param n Exclusive upper bound.
 * @return Scaled pseudo-random value.
 */
int Rnd(int n)
{
    RandSeed = RandSeed * RandA + RandB;
    RandA = (RandA ^ RandSeed) + (RandSeed >> 4);
    RandB -= 0x10101010;
    RandB += RandSeed >> 3;
    return ((RandSeed & 0xffff) * n) >> 16;
}

/**
 * Rotate a fixed-point vector around the Y axis.
 *
 * @param ans Receives the rotated vector.
 * @param in Source vector.
 * @param a Fixed-angle rotation.
 */
void Utils_RotateY(CVector &ans, const CVector &in, int a)
{
    a &= UtilsAngleMask;
    // Sine and cosine of the angle come from the same table entry.
    ans.vx = ((in.vx >> 3) * SinCosTable[a].Cos +
              (in.vz >> 3) * SinCosTable[a].Sin) >> 9;
    ans.vy = in.vy;
    ans.vz = ((in.vz >> 3) * SinCosTable[a].Cos -
              (in.vx >> 3) * SinCosTable[a].Sin) >> 9;
}

/**
 * Normalize a fixed-point vector using the GTE square operation.
 *
 * @param Unit Receives the normalized vector, or zero for a zero-length input.
 * @param Vec Source vector.
 */
void Utils_CalcUnit(CVector &Unit, const CVector &Vec)
{
    CVector u(Vec.vx >> 12, Vec.vy >> 12, Vec.vz >> 12);
    int l;

    gte_ldlvl(&u);
    gte_sqr0();
    gte_stlvnl(&u);
    l = M3dMaths_SquareRoot0(SumSquaredComponents(u.vx, u.vy, u.vz));
    if (l != 0)
    {
        Unit.vx = Vec.vx / l;
        Unit.vy = Vec.vy / l;
        Unit.vz = Vec.vz / l;
    }
    else
    {
        Unit.vx = 0;
        Unit.vy = 0;
        Unit.vz = 0;
    }
}

/**
 * Convert a magnitude and fixed-angle direction to a Cartesian vector.
 *
 * @param v Receives the Cartesian vector.
 * @param r Vector magnitude.
 * @param a Direction angles.
 */
void Utils_GetVecFromMagDir(CVector &v, int r, const CSVector &a)
{
    v.vx = -(((r * Utils_Cosine(a.vx)) >> 12) * Utils_Sine(a.vy));
    v.vy = r * Utils_Sine(a.vx);
    v.vz = -(((r * Utils_Cosine(a.vx)) >> 12) * Utils_Cosine(a.vy));
}

/**
 * Measure three-dimensional distance between fixed-point positions.
 *
 * @param a First position.
 * @param b Second position.
 * @return Distance in whole world units.
 */
unsigned int Utils_Dist(const CVector &a, const CVector &b)
{
    CVector u;
    u.vx = (a.vx - b.vx) >> 12;
    u.vy = (a.vy - b.vy) >> 12;
    u.vz = (a.vz - b.vz) >> 12;
    return M3dMaths_SquareRoot0(SquaredLength(u.vx, u.vy, u.vz));
}

/**
 * Measure horizontal-plane distance between fixed-point positions.
 *
 * @param a First position.
 * @param b Second position.
 * @return XZ-plane distance in whole world units.
 */
unsigned int Utils_XZDist(const CVector &a, const CVector &b)
{
    int x = (a.vx - b.vx) >> 12;
    int z = (a.vz - b.vz) >> 12;
    return M3dMaths_SquareRoot0(SquaredLength(x, z));
}

/**
 * Compute a fast octahedral approximation of three-dimensional distance.
 *
 * @param a First position.
 * @param b Second position.
 * @return Approximate distance in whole world units.
 */
unsigned int Utils_CrapDist(const CVector &a, const CVector &b)
{
    CVector u;
    u.vx = a.vx - b.vx;
    u.vy = a.vy - b.vy;
    u.vz = a.vz - b.vz;
    if (u.vx < 0)
        u.vx = -u.vx;
    if (u.vy < 0)
        u.vy = -u.vy;
    if (u.vz < 0)
        u.vz = -u.vz;
    if (u.vx < u.vy)
    {
        if (u.vy < u.vz)
        {
            return ((u.vx >> 2) + (u.vy >> 1) + u.vz) >> 12;
        }
        else if (u.vz < u.vx)
        {
            return ((u.vz >> 2) + (u.vx >> 1) + u.vy) >> 12;
        }
        else
        {
            return ((u.vx >> 2) + (u.vz >> 1) + u.vy) >> 12;
        }
    }
    else
    {
        if (u.vx < u.vz)
        {
            return ((u.vy >> 2) + (u.vx >> 1) + u.vz) >> 12;
        }
        else if (u.vz < u.vy)
        {
            return ((u.vz >> 2) + (u.vy >> 1) + u.vx) >> 12;
        }
        else
        {
            return ((u.vy >> 2) + (u.vz >> 1) + u.vx) >> 12;
        }
    }
}

/**
 * Calculate the fixed-angle direction from one position to another.
 *
 * @param Dir Receives pitch and heading.
 * @param From Origin position.
 * @param To Target position.
 * @return Horizontal distance to the target.
 */
int Utils_CalcAim(CSVector &Dir, const CVector &From, const CVector &To)
{
    int dx = (To.vx - From.vx) >> 12;
    int dy = (To.vy - From.vy) >> 12;
    int dz = (To.vz - From.vz) >> 12;

    if (dz != 0)
    {
        if (dz > 0)
        {
            Dir.vy = UtilsHalfTurn - catan((dx << 12) / (-dz));
        }
        else
        {
            Dir.vy = catan((dx << 12) / dz);
        }
    }
    else
    {
        Dir.vy = (dx <= 0) ? UtilsQuarterTurn : -UtilsQuarterTurn;
    }

    unsigned int d = M3dMaths_SquareRoot0(SquaredLength(dx, dz));
    if (d != 0)
    {
        const unsigned int vertical = dy;
        if (dy > 0)
        {
            Dir.vx = catan((vertical << 12) / d);
        }
        else
        {
            Dir.vx = -catan((-vertical << 12) / d);
        }
    }
    else
    {
        Dir.vx = (dy <= 0) ? -UtilsQuarterTurn : UtilsQuarterTurn;
    }

    Dir.vz = 0;
    Dir.vx &= UtilsAngleMask;
    Dir.vy &= UtilsAngleMask;
    return d;
}

/**
 * Accelerate toward an ideal orientation over the shortest wrapped arc.
 *
 * @param Current Current orientation.
 * @param AngVel Angular velocity, cleared when already aligned.
 * @param AngAcc Receives the angular acceleration.
 * @param Ideal Desired orientation.
 * @param accfactor Acceleration scale.
 */
void Utils_TurnTowards(CSVector Current, CSVector &AngVel, CSVector &AngAcc,
                       CSVector Ideal, int accfactor)
{
    CSVector angdiff;
    angdiff.vx = Ideal.vx - Current.vx;
    angdiff.vy = Ideal.vy - Current.vy;

    if (angdiff.vx < -UtilsHalfTurn)
    {
        angdiff.vx += UtilsFullTurn;
    }
    if (angdiff.vx > UtilsHalfTurn)
    {
        angdiff.vx -= UtilsFullTurn;
    }
    if (angdiff.vy < -UtilsHalfTurn)
    {
        angdiff.vy += UtilsFullTurn;
    }
    if (angdiff.vy > UtilsHalfTurn)
    {
        angdiff.vy -= UtilsFullTurn;
    }

    if (angdiff.vx == 0 && angdiff.vy == 0)
    {
        AngVel.vx = 0;
        AngVel.vy = 0;
    }
    else
    {
        AngAcc.vx = (accfactor * angdiff.vx) >> 8;
        AngAcc.vy = (accfactor * angdiff.vy) >> 8;
    }
}

/** Clear all queued explosion records. */
void Utils_ClearExplosionStack(void)
{
    ExplosionStackIndex = 0;
}

/**
 * Compare two strings using ASCII case folding. Two null pointers compare
 * equal. With two strings, the first byte is always compared. A zero limit
 * wraps on the first decrement and acts like an unbounded comparison.
 *
 * @param pA First string.
 * @param pB Second string.
 * @param MaxLen Maximum bytes to compare, with zero treated as unlimited.
 * @return Nonzero when the bounded strings are equal.
 */
int Utils_CompareStrings(const char *pA, const char *pB, unsigned int MaxLen)
{
    char lettera, letterb;
    if (!pA && !pB)
        return 1;
    if (!pA || !pB)
        return 0;

    do
    {
        lettera = *pA++;
        letterb = *pB++;
        if (lettera >= 'A' && lettera <= 'Z')
            lettera += 'a' - 'A';
        if (letterb >= 'A' && letterb <= 'Z')
            letterb += 'a' - 'A';
        if (lettera != letterb)
            break;
        MaxLen--;
    } while (lettera != 0 && MaxLen != 0);

    return lettera == letterb;
}

/**
 * Copy a null-terminated string, including its terminator.
 *
 * @param pSource Source string.
 * @param pDest Destination buffer.
 */
void Utils_CopyString(const char *pSource, char *pDest)
{
    do
    {
        *pDest++ = *pSource++;
    } while (pSource[-1] != 0);
}

/**
 * Approximate inverse cosine through a binary search of the trig table.
 *
 * @param a Fixed-point cosine.
 * @return Fixed-angle result.
 */
int Utils_ArcCos(int a)
{
    int flag = 0;
    int t;
    int d;
    int c;

    if (a < 0)
    {
        a = -a;
        flag = 1;
    }

    d = UtilsQuarterTurn / 4;
    t = UtilsQuarterTurn / 2;

    for (;;)
    {
        c = SinCosTable[t].Cos;
        if (a < c)
        {
            t += d;
        }
        else if (c == a)
        {
            break;
        }
        else
        {
            t -= d;
        }
        d >>= 1;
        if (d == 0)
            break;
    }

    if (flag)
    {
        return UtilsHalfTurn - t;
    }
    return t;
}

/**
 * Test whether collision geometry leaves an unobstructed line of sight.
 *
 * @param pos0 Ray start.
 * @param pos1 Ray end.
 * @return Nonzero when no item blocks the ray.
 */
int Utils_LineOfSight(const CVector &pos0, const CVector &pos1)
{
    SLineInfo line_info;

    line_info.StartCoords.vx = pos0.vx;
    line_info.StartCoords.vy = pos0.vy;
    line_info.StartCoords.vz = pos0.vz;
    line_info.EndCoords.vx = pos1.vx;
    line_info.EndCoords.vy = pos1.vy;
    line_info.EndCoords.vz = pos1.vz;

    LineOfSightCheck = 1;

    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);

    LineOfSightCheck = 0;

    return line_info.pItem == 0;
}

/**
 * Cast a vertical collision ray and return the floor height beneath a point.
 *
 * @param pos Reference position.
 * @param above Distance to search above the point.
 * @param below Distance to search below the point.
 * @return Fixed-point floor height, or -1 when no upward-facing floor is hit.
 */
int Utils_GetGroundHeight(const CVector &pos, int above, int below)
{
    SLineInfo line_info;

    line_info.StartCoords.vx = pos.vx;
    line_info.StartCoords.vy = pos.vy - (above << 12);
    line_info.StartCoords.vz = pos.vz;
    line_info.EndCoords.vx = pos.vx;
    line_info.EndCoords.vy = pos.vy + (below << 12);
    line_info.EndCoords.vz = pos.vz;

    M3dColij_InitLineInfo(&line_info);
    line_info.RecordTriggerZoneHits = 0;
    M3dZone_LineToItem(&line_info, 1);

    if (line_info.pItem && line_info.Normal.vy <= -3 * ONE / 4)
        return line_info.Position.vy;
    return -1;
}

/**
 * Destroy or kill every live body inside an axis-aligned box.
 *
 * @param min Inclusive lower bounds.
 * @param max Inclusive upper bounds.
 * @param p_list First body in the intrusive list.
 * @param use_die Call each body's Die when true; otherwise delete the body.
 * @return Number of affected bodies.
 */
int Utils_KillObjectsInBox(const CVector &min, const CVector &max, CBody *p_list, bool use_die)
{
    int killed = 0;
    while (p_list)
    {
        CBody *p_next = static_cast<CBody *>(p_list->mNextItem);
        if (!p_list->IsDead())
        {
            CVector pos = p_list->mPos;
            if (pos.vx >= min.vx && pos.vx <= max.vx &&
                pos.vz >= min.vz && pos.vz <= max.vz &&
                pos.vy >= min.vy && pos.vy <= max.vy)
            {
                if (use_die)
                {
                    p_list->Die();
                }
                else
                {
                    delete p_list;
                }
                killed++;
            }
        }
        p_list = p_next;
    }
    return killed;
}

/**
 * Remove every baddy, environment object, power-up, and suspended body in a box.
 *
 * @param min Inclusive lower bounds.
 * @param max Inclusive upper bounds.
 * @return Number of affected bodies.
 */
int Utils_KillEverythingInBox(const CVector &min, const CVector &max)
{
    int killed;
    killed = Utils_KillObjectsInBox(min, max,
                                    BaddyList, true) +
             Utils_KillObjectsInBox(
                 min, max,
                 EnvironmentalObjectList, true);
    killed += Utils_KillObjectsInBox(
        min, max, PowerUpList, true);
    killed += Utils_KillObjectsInBox(
        min, max, SuspendedList, false);
    return killed;
}

/**
 * Change object and light visibility inside or outside an axis-aligned box.
 *
 * @param min Lower bounds of the selection box.
 * @param max Upper bounds of the selection box.
 * @param visible Whether selected objects should be shown.
 * @param in Select objects inside the box when true; when false, select
 *           objects outside the box's range on all three axes.
 */
void Utils_SetVisibilityInBox(const CVector &min, const CVector &max, bool visible, bool in)
{
    int minvx = min.vx;
    int minvy = min.vy;
    int minvz = min.vz;
    int maxvx = max.vx;
    int maxvy = max.vy;
    int maxvz = max.vz;
    // The renderer selects one hide bit per camera.
    enum { HideFromFirstCamera = 1, HideFromSecondCamera = 1 << 6 };
    int SetFlags;
    int ClearFlags;

    if (pCurrentPlayer == 0 || GNumberOfPlayers == 1 || GGame == 7)
    {
        SetFlags = HideFromFirstCamera | HideFromSecondCamera;
    }
    else
    {
        SetFlags = HideFromFirstCamera;
        if (pCurrentPlayer == MechList)
        {
            SetFlags = HideFromSecondCamera;
        }
    }

    ClearFlags = ~SetFlags;
    if (visible)
    {
        SetFlags = 0;
    }
    else
    {
        ClearFlags = -1;
    }

    Item *p_item = EnviroList;
    while (p_item != 0)
    {
        SPSXRegion *region = &PSXRegion[p_item->Region];
        if (region->Usable != 0)
        {
            int posvx = p_item->Position.vx;
            int posvy = p_item->Position.vy;
            int posvz = p_item->Position.vz;

            if (in)
            {
                if (posvx >= minvx && posvx <= maxvx &&
                    posvz >= minvz && posvz <= maxvz &&
                    posvy >= minvy && posvy <= maxvy)
                {
                    p_item->Flags = (p_item->Flags & ClearFlags) | SetFlags;
                }
            }
            else
            {
                if ((posvx < minvx || posvx > maxvx) &&
                    (posvz < minvz || posvz > maxvz) &&
                    (posvy < minvy || posvy > maxvy))
                {
                    p_item->Flags = (p_item->Flags & ClearFlags) | SetFlags;
                }
            }
        }
        p_item = p_item->NextItem;
    }

    CPowerUp *pUp = (CPowerUp *)PowerUpList;
    while (pUp != 0)
    {
        if (in)
        {
            if (pUp->mPos.vx >= minvx && pUp->mPos.vx <= maxvx &&
                pUp->mPos.vz >= minvz && pUp->mPos.vz <= maxvz &&
                pUp->mPos.vy >= minvy && pUp->mPos.vy <= maxvy)
            {
                pUp->mFlags = (pUp->mFlags & ClearFlags) | SetFlags;
            }
        }
        else
        {
            if ((pUp->mPos.vx < minvx || pUp->mPos.vx > maxvx) &&
                (pUp->mPos.vz < minvz || pUp->mPos.vz > maxvz) &&
                (pUp->mPos.vy < minvy || pUp->mPos.vy > maxvy))
            {
                pUp->mFlags = (pUp->mFlags & ClearFlags) | SetFlags;
            }
        }
        pUp = (CPowerUp *)(pUp->mNextItem);
    }

    CBody *pSuspended = SuspendedList;
    while (pSuspended != 0)
    {
        if (in)
        {
            if (pSuspended->mPos.vx >= minvx && pSuspended->mPos.vx <= maxvx &&
                pSuspended->mPos.vz >= minvz && pSuspended->mPos.vz <= maxvz &&
                pSuspended->mPos.vy >= minvy && pSuspended->mPos.vy <= maxvy)
            {
                pSuspended->mFlags = (pSuspended->mFlags & ClearFlags) | SetFlags;
            }
        }
        else
        {
            if ((pSuspended->mPos.vx < minvx || pSuspended->mPos.vx > maxvx) &&
                (pSuspended->mPos.vz < minvz || pSuspended->mPos.vz > maxvz) &&
                (pSuspended->mPos.vy < minvy || pSuspended->mPos.vy > maxvy))
            {
                pSuspended->mFlags = (pSuspended->mFlags & ClearFlags) | SetFlags;
            }
        }
        pSuspended = static_cast<CBody *>(pSuspended->mNextItem);
    }

    CBody *pEnvObj = EnvironmentalObjectList;
    while (pEnvObj != 0)
    {
        if (in)
        {
            if (pEnvObj->mPos.vx >= minvx && pEnvObj->mPos.vx <= maxvx &&
                pEnvObj->mPos.vz >= minvz && pEnvObj->mPos.vz <= maxvz &&
                pEnvObj->mPos.vy >= minvy && pEnvObj->mPos.vy <= maxvy)
            {
                pEnvObj->mFlags = (pEnvObj->mFlags & ClearFlags) | SetFlags;
            }
        }
        else
        {
            if ((pEnvObj->mPos.vx < minvx || pEnvObj->mPos.vx > maxvx) &&
                (pEnvObj->mPos.vz < minvz || pEnvObj->mPos.vz > maxvz) &&
                (pEnvObj->mPos.vy < minvy || pEnvObj->mPos.vy > maxvy))
            {
                pEnvObj->mFlags = (pEnvObj->mFlags & ClearFlags) | SetFlags;
            }
        }
        pEnvObj = static_cast<CBody *>(pEnvObj->mNextItem);
    }

    CBit *pBit = NonRenderedBitList;
    while (pBit != 0)
    {
        if (pBit->mType == 2)
        {
            CLight *light = static_cast<CLight *>(pBit);
            if (in)
            {
                if (pBit->mPos.vx >= minvx && pBit->mPos.vx <= maxvx &&
                    pBit->mPos.vz >= minvz && pBit->mPos.vz <= maxvz &&
                    pBit->mPos.vy >= minvy && pBit->mPos.vy <= maxvy)
                {
                    if (visible)
                    {
                        light->mOn = 1;
                    }
                    else if (GNumberOfPlayers == 1)
                    {
                        light->mOn = 0;
                    }
                }
            }
            else
            {
                if ((pBit->mPos.vx < minvx || pBit->mPos.vx > maxvx) &&
                    (pBit->mPos.vz < minvz || pBit->mPos.vz > maxvz) &&
                    (pBit->mPos.vy < minvy || pBit->mPos.vy > maxvy))
                {
                    if (visible)
                    {
                        light->mOn = 1;
                    }
                    else if (GNumberOfPlayers == 1)
                    {
                        light->mOn = 0;
                    }
                }
            }
        }
        pBit = pBit->mNext;
    }
}

/**
 * Calculate camera-relative stereo attenuation for a world-space sound.
 *
 * @param pos Sound position.
 * @param near Distance at which both channels remain at full volume.
 * @param far Distance at which the sound becomes inaudible.
 * @return Packed left/right 12-bit attenuation plus the rear-channel flag.
 */
unsigned int Utils_CalculateSpatialAttenuation(const CVector &pos, int near, int far)
{
    enum { FullVolume = 4095, RightChannelShift = 16 };
    const unsigned int RearChannel = 1u << 31;
    int vol;

    // Convert the listener position to 20.12, keeping the low word on each axis.
    const Uint32 fixedUnit = ONE;
    CVector cam_pos(
        MikeCamera[Camera_CurrentMikeCamera].Position.vx * fixedUnit,
        MikeCamera[Camera_CurrentMikeCamera].Position.vy * fixedUnit,
        MikeCamera[Camera_CurrentMikeCamera].Position.vz * fixedUnit);

    int d = Utils_CrapDist(pos, cam_pos);
    if (d <= near)
        return FullVolume | (FullVolume << RightChannelShift);
    if (d >= far)
        return 0;

    vol = ((far - d) * FullVolume) / far;

    gte_SetRotMatrix(&MikeCamera[Camera_CurrentMikeCamera].View);

    CVector centre;
    centre.vx = (pos.vx >> 12) - MikeCamera[Camera_CurrentMikeCamera].Position.vx;
    centre.vy = (pos.vy >> 12) - MikeCamera[Camera_CurrentMikeCamera].Position.vy;
    centre.vz = (pos.vz >> 12) - MikeCamera[Camera_CurrentMikeCamera].Position.vz;

    gte_ldlvl(&centre);
    gte_rtir();
    gte_stlvl(&centre);

    if (!(centre.vx | centre.vz))
        return vol | (vol << RightChannelShift);

    short heading = (UtilsQuarterTurn - ratan2(centre.vz, centre.vx)) & UtilsAngleMask;
    unsigned int behind = 0;
    if (heading > UtilsQuarterTurn && heading < 3 * UtilsQuarterTurn)
    {
        behind = RearChannel;
        vol -= vol >> 4;
    }

    unsigned int left;
    unsigned int right;
    if (heading < UtilsHalfTurn)
    {
        left = vol - ((vol * Utils_Sine(heading)) >> 12);
        right = vol;
    }
    else
    {
        left = vol;
        right = vol + ((vol * Utils_Sine(heading)) >> 12);
    }

    return left | (right << RightChannelShift) | behind;
}
