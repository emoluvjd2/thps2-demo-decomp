// UTILS.cpp -- Timing, fixed-point math, collision tests and visibility.

#include "TYPES.h"
#include "globals.h"
#include "UTILS.h"
#include "RANDOMPARAMS.h"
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
#include "CBIT.h"
#include "CNONRENDEREDBIT.h"
#include "CLIGHT.h"
#include "SCAMERA.h"
#include "OB.h"
#include "POWERUP.h"
#include <LIBGPU.H>
#include "DBAPI.h"
#include "FADEPAGE.h"
#include "FILEIO.h"
#include "FRONTTIMERS.h"
#include "PDOUBLEBUFFER.h"
#include "DB.h"
#include "CBRUCE.h"
#include "RCOSSIN.h"
#include "CAMERASELECTION.h"
#include "ENVIROLIST.h"
#include "BODYLISTS.h"
#include "BIT.h"
#include "MECHLIST.h"
#include "M3DMATHS.h"
#include "SFX.h"
#include "CPOWERUP.h"

/** Explosions waiting to happen: place, kind, size, damage and importance. Nothing adds any. */
static const Sint32 EXPLOSION_STACK_SIZE = 3;
CVector ExplosionCentre[EXPLOSION_STACK_SIZE];
Sint32 ExplosionType[EXPLOSION_STACK_SIZE];
Sint32 ExplosionRadius[EXPLOSION_STACK_SIZE];
Sint32 ExplosionDamage[EXPLOSION_STACK_SIZE];
Sint32 ExplosionPriority[EXPLOSION_STACK_SIZE];
Sint32 ExplosionStackIndex = 0;

/** Vertical blanks left in the fade, those of the whole fade, and its EFadeMode. */
volatile Uint32 GameFade = 0;
Sint32 GameFadeStart = 0;
Sint32 GameFadeMode = 0;

/** Vertical blanks since the start; the second stops while the game does. */
volatile Uint32 Vblanks = 0;
volatile Uint32 Xblanks = 0;

/** Nothing uses these two. */
Uint32 LastVblanks = 0;
Sint32 DoDisplayDraw = 0;

/** Whether the vertical blank callback advances the fade and the reverb timer. */
volatile Sint32 DoVblankProcessing = 1;

/** Nothing uses it. */
Sint32 VblankUpdateBar = 0;

/** State of the random number generator; each number changes all three. */
static Sint32 RandSeed;
static Sint32 RandA;
static Sint32 RandB;

/**
 * Fade the picture to black.
 *
 * @param Time  Number of vertical blanks the fade takes.
 * @param Mode  How the picture disappears.
 */
void Utils_StartFade(Sint32 Time, Sint32 Mode)
{
    GameFade = GameFadeStart = Time;
    GameFadeMode = Mode;
}

/** End a fade at once and clear the screen. */
void Utils_StopFade(void)
{
    GameFade = 0;
    Front_ClearScreen();
}

/** What a fade takes from a color in one vertical blank, and the size of its squares. */
enum { FadeStep = 8, FadeSquareSize = 16 };

/** Vertical blanks that make a square black: each darkens one color in turn, or all three. */
enum { FadeSquareColorTime = 3 * 256 / FadeStep, FadeSquareTime = 256 / FadeStep };

/** Let a quad take a little of one color away: in turn blue, red and green. */
static inline void SetFadeColor(POLY_F4 *poly)
{
    if (GameFade % 3 == 0)
    {
        setRGB0(poly, 0, 0, FadeStep);
    }
    else if (GameFade % 3 == 1)
    {
        setRGB0(poly, 0, FadeStep, 0);
    }
    else
    {
        setRGB0(poly, FadeStep, 0, 0);
    }
}

/** Stretch a quad between two corners. */
static inline void SetFadeCorners(POLY_F4 *poly, Sint32 left, Sint32 top, Sint32 right, Sint32 bottom)
{
    poly->x0 = left;
    poly->x1 = right;
    poly->y0 = top;
    poly->y1 = top;
    poly->x2 = left;
    poly->x3 = right;
    poly->y2 = bottom;
    poly->y3 = bottom;
}

/**
 * Count the time spent loading and the rest, advance the fade and the
 * reverb-depth timer. A fade darkens the picture that is on the screen, as a
 * whole or in the squares that its edge has passed; the edge moves from the top
 * left corner to the bottom right one.
 */
void Utils_VblankProcessing(void)
{
    if (Loading)
    {
        LoadingTime++;
    }
    else
    {
        ProcessingTime++;
    }

    if (GameFade != 0)
    {
        static POLY_F4 aPoly;
        static DRAWENV DrawEnv;

        DrawSync(0);
        SetDefDrawEnv(&DrawEnv, 0, pOtherBuffer->Top, SCREENWIDTH, SCREENHEIGHT);
        PutDrawEnv(&DrawEnv);

        DR_TPAGE ptpage;
        ptpage.tag = FadePageTag;
        ptpage.code[0] = FadeSubtractiveMode;
        DrawSync(0);
        DrawPrim(&ptpage);

        setPolyF4(&aPoly);
        setSemiTrans(&aPoly, 1);
        GameFade--;

        switch (GameFadeMode)
        {
        case FADE_WHOLE:
            SetFadeColor(&aPoly);
            SetFadeCorners(&aPoly, 0, 0, SCREENWIDTH, SCREENHEIGHT);
            DrawPrim(&aPoly);
            DrawSync(0);
            break;
        case FADE_SQUARES_COLOR:
            // The edge arrives FadeSquareColorTime blanks before the end, so that the last square gets black too.
            SetFadeColor(&aPoly);
            for (Sint32 x = 0; x < SCREENWIDTH; x += FadeSquareSize)
            {
                for (Sint32 y = 0; y < SCREENHEIGHT; y += FadeSquareSize)
                {
                    if ((x + y) * (GameFadeStart - FadeSquareColorTime) / (SCREENWIDTH + SCREENHEIGHT) < GameFadeStart - GameFade)
                    {
                        SetFadeCorners(&aPoly, x, y, x + FadeSquareSize, y + FadeSquareSize);
                        DrawPrim(&aPoly);
                    }
                }
            }
            break;
        case FADE_SQUARES:
            // The edge arrives FadeSquareTime blanks before the end.
            setRGB0(&aPoly, FadeStep, FadeStep, FadeStep);
            for (Sint32 x = 0; x < SCREENWIDTH; x += FadeSquareSize)
            {
                for (Sint32 y = 0; y < SCREENHEIGHT; y += FadeSquareSize)
                {
                    if ((x + y) * (GameFadeStart - FadeSquareTime) / (SCREENWIDTH + SCREENHEIGHT) < GameFadeStart - GameFade)
                    {
                        SetFadeCorners(&aPoly, x, y, x + FadeSquareSize, y + FadeSquareSize);
                        DrawPrim(&aPoly);
                    }
                }
            }
            break;
        }
    }

    if (SFX_ReverbDepthSetTimer != 0)
    {
        if (--SFX_ReverbDepthSetTimer == 0)
        {
            SFX_SetReverbDepth(SFX_REVERB_DELAYED_DEPTH, SFX_REVERB_DELAYED_DEPTH);
        }
    }
}

/**
 * Service the display and the sound on every vertical blank. Vblanks always
 * advances, Xblanks only while the game is neither paused nor frozen. The fade and
 * the reverb timer advance even then, as long as DoVblankProcessing is set.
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
 * Wait for a number of vertical blanks.
 *
 * @param Time Number of vblanks to wait.
 */
void Pause(Sint32 Time)
{
    Sint32 Until = Vblanks + Time;
    while (Vblanks < Until)
    {
    }
}

/**
 * Start a new sequence of random numbers.
 *
 * @param a Initial seed.
 */
void Utils_InitialRand(Sint32 a)
{
    RandSeed = a;
    RandA = RandInitialMultiplier;
    RandB = RandInitialIncrement;
}

/**
 * Return the next random number, from 0 to n - 1.
 */
Sint32 Rnd(Sint32 n)
{
    RandSeed = RandSeed * RandA + RandB;
    RandA = (RandA ^ RandSeed) + (RandSeed >> 4);
    RandB += (RandSeed >> 3) - RandIncrementStep;
    return ((RandSeed & RandSampleMask) * n) >> RandSampleBits;
}

/**
 * Rotate a fixed-point vector around the Y axis. The coordinates lose three bits
 * before the multiplication and nine after it, so that the products fit.
 *
 * @param ans Receives the rotated vector.
 * @param in Source vector.
 * @param a Fixed-angle rotation.
 */
void Utils_RotateY(CVector &ans, const CVector &in, Sint32 a)
{
    a &= AngleMask;
    // Sine and cosine of the angle come from the same table entry.
    ans.vx = ((in.vx >> 3) * SinCosTable[a].Cos + (in.vz >> 3) * SinCosTable[a].Sin) >> 9;
    ans.vy = in.vy;
    ans.vz = ((in.vz >> 3) * SinCosTable[a].Cos - (in.vx >> 3) * SinCosTable[a].Sin) >> 9;
}

/**
 * Scale a fixed-point vector to length ONE.
 *
 * @param Unit Receives the vector of length ONE, or zero when Vec has no length in
 *             whole units.
 * @param Vec Source vector.
 */
void Utils_CalcUnit(CVector &Unit, const CVector &Vec)
{
    CVector u(Vec.vx >> FRACBITS, Vec.vy >> FRACBITS, Vec.vz >> FRACBITS);
    Sint32 l;

    gte_ldlvl(&u);
    gte_sqr0();
    gte_stlvnl(&u);
    l = M3dMaths_SquareRoot0(u.vx + u.vy + u.vz);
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
void Utils_GetVecFromMagDir(CVector &v, Sint32 r, const CSVector &a)
{
    v.vx = -(((r * Cosine(a.vx)) >> FRACBITS) * Sine(a.vy));
    v.vy = r * Sine(a.vx);
    v.vz = -(((r * Cosine(a.vx)) >> FRACBITS) * Cosine(a.vy));
}

/**
 * Measure three-dimensional distance between fixed-point positions.
 *
 * @param a First position.
 * @param b Second position.
 * @return Distance in whole world units.
 */
Uint32 Utils_Dist(const CVector &a, const CVector &b)
{
    CVector u;
    u.vx = (a.vx - b.vx) >> FRACBITS;
    u.vy = (a.vy - b.vy) >> FRACBITS;
    u.vz = (a.vz - b.vz) >> FRACBITS;
    return M3dMaths_SquareRoot0(u.vx * u.vx + u.vy * u.vy + u.vz * u.vz);
}

/**
 * Measure horizontal-plane distance between fixed-point positions.
 *
 * @param a First position.
 * @param b Second position.
 * @return XZ-plane distance in whole world units.
 */
Uint32 Utils_XZDist(const CVector &a, const CVector &b)
{
    Sint32 x = (a.vx - b.vx) >> FRACBITS;
    Sint32 z = (a.vz - b.vz) >> FRACBITS;
    return M3dMaths_SquareRoot0(x * x + z * z);
}

/**
 * Estimate a distance quickly: the largest difference, half the middle one and a
 * quarter of the smallest.
 *
 * @param a First position.
 * @param b Second position.
 * @return Approximate distance in whole world units.
 */
Uint32 Utils_CrapDist(const CVector &a, const CVector &b)
{
    CVector u;
    u.vx = a.vx - b.vx;
    u.vy = a.vy - b.vy;
    u.vz = a.vz - b.vz;
    if (u.vx < 0) u.vx = -u.vx;
    if (u.vy < 0) u.vy = -u.vy;
    if (u.vz < 0) u.vz = -u.vz;
    if (u.vx < u.vy)
    {
        if (u.vy < u.vz)
        {
            return ((u.vx >> 2) + (u.vy >> 1) + u.vz) >> FRACBITS;
        }
        else if (u.vz < u.vx)
        {
            return ((u.vz >> 2) + (u.vx >> 1) + u.vy) >> FRACBITS;
        }
        else
        {
            return ((u.vx >> 2) + (u.vz >> 1) + u.vy) >> FRACBITS;
        }
    }
    else
    {
        if (u.vx < u.vz)
        {
            return ((u.vy >> 2) + (u.vx >> 1) + u.vz) >> FRACBITS;
        }
        else if (u.vz < u.vy)
        {
            return ((u.vz >> 2) + (u.vy >> 1) + u.vx) >> FRACBITS;
        }
        else
        {
            return ((u.vy >> 2) + (u.vz >> 1) + u.vx) >> FRACBITS;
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
Sint32 Utils_CalcAim(CSVector &Dir, const CVector &From, const CVector &To)
{
    Sint32 dx = (To.vx - From.vx) >> FRACBITS;
    Sint32 dy = (To.vy - From.vy) >> FRACBITS;
    Sint32 dz = (To.vz - From.vz) >> FRACBITS;

    if (dz != 0)
    {
        if (dz > 0)
        {
            Dir.vy = HalfTurn - catan((dx << FRACBITS) / (-dz));
        }
        else
        {
            Dir.vy = catan((dx << FRACBITS) / dz);
        }
    }
    else
    {
        Dir.vy = (dx <= 0) ? QuarterTurn : -QuarterTurn;
    }

    Uint32 d = M3dMaths_SquareRoot0(dx * dx + dz * dz);
    if (d != 0)
    {
        if (dy > 0)
        {
            Dir.vx = catan((dy << FRACBITS) / d);
        }
        else
        {
            Dir.vx = -catan((-dy << FRACBITS) / d);
        }
    }
    else
    {
        Dir.vx = (dy <= 0) ? -QuarterTurn : QuarterTurn;
    }

    Dir.vz = 0;
    Dir.vx &= AngleMask;
    Dir.vy &= AngleMask;
    return d;
}

/**
 * Accelerate toward an ideal pitch and heading, the short way around.
 *
 * @param Current Current orientation.
 * @param AngVel Angular velocity, cleared when already aligned.
 * @param AngAcc Receives the angular acceleration; left alone when already aligned.
 * @param Ideal Desired orientation.
 * @param accfactor Part of the angle left that becomes acceleration, in 256ths.
 */
void Utils_TurnTowards(CSVector Current, CSVector &AngVel, CSVector &AngAcc, CSVector Ideal, Sint32 accfactor)
{
    CSVector angdiff;
    angdiff.vx = Ideal.vx - Current.vx;
    angdiff.vy = Ideal.vy - Current.vy;

    if (angdiff.vx < -HalfTurn)
    {
        angdiff.vx += FullTurn;
    }
    if (angdiff.vx > HalfTurn)
    {
        angdiff.vx -= FullTurn;
    }
    if (angdiff.vy < -HalfTurn)
    {
        angdiff.vy += FullTurn;
    }
    if (angdiff.vy > HalfTurn)
    {
        angdiff.vy -= FullTurn;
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

/** Forget the explosions waiting to happen. */
void Utils_ClearExplosionStack(void)
{
    ExplosionStackIndex = 0;
}

/**
 * Compare two strings without regard to case. Two null pointers are equal.
 *
 * @param pA First string.
 * @param pB Second string.
 * @param MaxLen Number of letters to compare at most; 0 means all.
 * @return Nonzero when the strings are equal that far.
 */
Sint32 Utils_CompareStrings(const char *pA, const char *pB, Uint32 MaxLen)
{
    char lettera, letterb;
    if (!pA && !pB) return 1;
    if (!pA || !pB) return 0;

    do
    {
        lettera = *pA++;
        letterb = *pB++;
        if (lettera >= 'A' && lettera <= 'Z') lettera += 'a' - 'A';
        if (letterb >= 'A' && letterb <= 'Z') letterb += 'a' - 'A';
        if (lettera != letterb) break;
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
 * Find the angle of a cosine by halving steps in the table of cosines.
 *
 * @param a Fixed-point cosine.
 * @return The angle, from 0 to half a turn; it can be a step or two off.
 */
Sint32 Utils_ArcCos(Sint32 a)
{
    Sint32 flag = 0;
    Sint32 d;
    Sint32 t;

    if (a < 0)
    {
        a = -a;
        flag = 1;
    }

    d = QuarterTurn / 4;
    t = EighthTurn;

    do
    {
        Sint32 c = SinCosTable[t].Cos;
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
    } while (d);

    if (flag)
    {
        return HalfTurn - t;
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
Sint32 Utils_LineOfSight(const CVector &pos0, const CVector &pos1)
{
    SLineInfo line_info;

    COPYVEC(line_info.StartCoords, pos0);
    COPYVEC(line_info.EndCoords, pos1);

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
 * @param above Distance to search above the point, in whole units.
 * @param below Distance to search below the point, in whole units.
 * @return Fixed-point height of the first surface, or NoGroundHeight when there is
 *         none or it is steeper than about 41 degrees.
 */
Sint32 Utils_GetGroundHeight(const CVector &pos, Sint32 above, Sint32 below)
{
    SLineInfo line_info;

    line_info.StartCoords.vx = pos.vx;
    line_info.StartCoords.vy = pos.vy - (above << FRACBITS);
    line_info.StartCoords.vz = pos.vz;
    line_info.EndCoords.vx = pos.vx;
    line_info.EndCoords.vy = pos.vy + (below << FRACBITS);
    line_info.EndCoords.vz = pos.vz;

    M3dColij_InitLineInfo(&line_info);
    line_info.RecordTriggerZoneHits = 0;
    M3dZone_LineToItem(&line_info, 1);

    if (line_info.pItem && line_info.Normal.vy <= -3 * ONE / 4) return line_info.Position.vy;
    return NoGroundHeight;
}

/**
 * Destroy or kill every live body inside an axis-aligned box.
 *
 * @param min Inclusive lower bounds.
 * @param max Inclusive upper bounds.
 * @param p_list First body in the intrusive list.
 * @param use_die Let each body die when true; otherwise delete it.
 * @return Number of affected bodies.
 */
Sint32 Utils_KillObjectsInBox(const CVector &min, const CVector &max, CBody *p_list, bool use_die)
{
    Sint32 killed = 0;
    while (p_list)
    {
        CBody *p_next = (CBody *)p_list->mNextItem;
        if (!p_list->IsDead())
        {
            CVector pos = p_list->mPos;
            if (pos.vx >= min.vx && pos.vx <= max.vx && pos.vz >= min.vz && pos.vz <= max.vz && pos.vy >= min.vy && pos.vy <= max.vy)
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
Sint32 Utils_KillEverythingInBox(const CVector &min, const CVector &max)
{
    Sint32 killed = Utils_KillObjectsInBox(min, max, BaddyList, true) + Utils_KillObjectsInBox(min, max, EnvironmentalObjectList, true);
    killed += Utils_KillObjectsInBox(min, max, PowerUpList, true);
    killed += Utils_KillObjectsInBox(min, max, SuspendedList, false);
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
 *
 * With two players on the screen an object is hidden from the current player only,
 * and no light is switched off.
 */
void Utils_SetVisibilityInBox(const CVector &min, const CVector &max, bool visible, bool in)
{
    Sint32 minvx = min.vx;
    Sint32 minvy = min.vy;
    Sint32 minvz = min.vz;
    Sint32 maxvx = max.vx;
    Sint32 maxvy = max.vy;
    Sint32 maxvz = max.vz;
    // The second player's skater is the first of the list.
    Sint32 SetFlags;
    Sint32 ClearFlags;

    if (pCurrentPlayer == 0 || GNumberOfPlayers == 1 || GGame == GAME_HORSE)
    {
        SetFlags = ITEMFLAGS_INACTIVEINBOTH;
    }
    else
    {
        SetFlags = ITEMFLAGS_INACTIVE;
        if (pCurrentPlayer == MechList)
        {
            SetFlags = ITEMFLAGS_INACTIVE2;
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

    Item *p_item;
    for (p_item = EnviroList; p_item != 0; p_item = p_item->NextItem)
    {
        Sint32 posvx;
        Sint32 posvy;
        Sint32 posvz;

        if (PSXRegion[p_item->Region].Usable != RegionEmpty)
        {
            posvx = p_item->Position.vx;
            posvy = p_item->Position.vy;
            posvz = p_item->Position.vz;

            if (in)
            {
                if (posvx >= minvx && posvx <= maxvx && posvz >= minvz && posvz <= maxvz && posvy >= minvy && posvy <= maxvy)
                {
                    p_item->Flags = (p_item->Flags & ClearFlags) | SetFlags;
                }
            }
            else
            {
                if ((posvx < minvx || posvx > maxvx) && (posvz < minvz || posvz > maxvz) && (posvy < minvy || posvy > maxvy))
                {
                    p_item->Flags = (p_item->Flags & ClearFlags) | SetFlags;
                }
            }
        }
    }

    CPowerUp *pUp = (CPowerUp *)PowerUpList;
    while (pUp != 0)
    {
        if (in)
        {
            if (pUp->mPos.vx >= minvx && pUp->mPos.vx <= maxvx && pUp->mPos.vz >= minvz && pUp->mPos.vz <= maxvz && pUp->mPos.vy >= minvy && pUp->mPos.vy <= maxvy)
            {
                pUp->mFlags = (pUp->mFlags & ClearFlags) | SetFlags;
            }
        }
        else
        {
            if ((pUp->mPos.vx < minvx || pUp->mPos.vx > maxvx) && (pUp->mPos.vz < minvz || pUp->mPos.vz > maxvz) && (pUp->mPos.vy < minvy || pUp->mPos.vy > maxvy))
            {
                pUp->mFlags = (pUp->mFlags & ClearFlags) | SetFlags;
            }
        }
        pUp = (CPowerUp *)pUp->mNextItem;
    }

    CBody *pSuspended = SuspendedList;
    while (pSuspended != 0)
    {
        if (in)
        {
            if (pSuspended->mPos.vx >= minvx && pSuspended->mPos.vx <= maxvx && pSuspended->mPos.vz >= minvz && pSuspended->mPos.vz <= maxvz && pSuspended->mPos.vy >= minvy &&
                pSuspended->mPos.vy <= maxvy)
            {
                pSuspended->mFlags = (pSuspended->mFlags & ClearFlags) | SetFlags;
            }
        }
        else
        {
            if ((pSuspended->mPos.vx < minvx || pSuspended->mPos.vx > maxvx) && (pSuspended->mPos.vz < minvz || pSuspended->mPos.vz > maxvz) &&
                (pSuspended->mPos.vy < minvy || pSuspended->mPos.vy > maxvy))
            {
                pSuspended->mFlags = (pSuspended->mFlags & ClearFlags) | SetFlags;
            }
        }
        pSuspended = (CBody *)pSuspended->mNextItem;
    }

    CBody *pEnvObj = EnvironmentalObjectList;
    while (pEnvObj != 0)
    {
        if (in)
        {
            if (pEnvObj->mPos.vx >= minvx && pEnvObj->mPos.vx <= maxvx && pEnvObj->mPos.vz >= minvz && pEnvObj->mPos.vz <= maxvz && pEnvObj->mPos.vy >= minvy &&
                pEnvObj->mPos.vy <= maxvy)
            {
                pEnvObj->mFlags = (pEnvObj->mFlags & ClearFlags) | SetFlags;
            }
        }
        else
        {
            if ((pEnvObj->mPos.vx < minvx || pEnvObj->mPos.vx > maxvx) && (pEnvObj->mPos.vz < minvz || pEnvObj->mPos.vz > maxvz) &&
                (pEnvObj->mPos.vy < minvy || pEnvObj->mPos.vy > maxvy))
            {
                pEnvObj->mFlags = (pEnvObj->mFlags & ClearFlags) | SetFlags;
            }
        }
        pEnvObj = (CBody *)pEnvObj->mNextItem;
    }

    CBit *pBit = NonRenderedBitList;
    while (pBit != 0)
    {
        if (pBit->mType == BITTYPE_LIGHT)
        {
            if (in)
            {
                if (pBit->mPos.vx >= minvx && pBit->mPos.vx <= maxvx && pBit->mPos.vz >= minvz && pBit->mPos.vz <= maxvz && pBit->mPos.vy >= minvy && pBit->mPos.vy <= maxvy)
                {
                    if (visible)
                    {
                        ((CLight *)pBit)->SwitchOn();
                    }
                    else if (GNumberOfPlayers == 1)
                    {
                        ((CLight *)pBit)->SwitchOff();
                    }
                }
            }
            else
            {
                if ((pBit->mPos.vx < minvx || pBit->mPos.vx > maxvx) && (pBit->mPos.vz < minvz || pBit->mPos.vz > maxvz) && (pBit->mPos.vy < minvy || pBit->mPos.vy > maxvy))
                {
                    if (visible)
                    {
                        ((CLight *)pBit)->SwitchOn();
                    }
                    else if (GNumberOfPlayers == 1)
                    {
                        ((CLight *)pBit)->SwitchOff();
                    }
                }
            }
        }
        pBit = pBit->mNext;
    }
}

/**
 * Find how loud a sound in the world is for the camera, on the left and on the
 * right. The volume falls evenly from the camera on to far, but is not lowered up
 * to near, so it jumps there.
 *
 * @param pos Sound position.
 * @param near Distance up to which both sides have the full volume.
 * @param far Distance from which nothing is heard.
 * @return The volume on the left in the low half and on the right in the high one, up
 *         to 4095 each; the highest bit is set for a sound from behind.
 */
Uint32 Utils_CalculateSpatialAttenuation(const CVector &pos, Sint32 near, Sint32 far)
{
    enum { FullVolume = 4095, RightChannelShift = 16 };
    const Uint32 RearChannel = 1 << 31;
    Sint32 vol;

    // The camera's position is in whole units, the sound's in 20.12 fixed point.
    CVector cam_pos(MikeCamera[Camera_CurrentMikeCamera].Position.vx << FRACBITS,
                    MikeCamera[Camera_CurrentMikeCamera].Position.vy << FRACBITS,
                    MikeCamera[Camera_CurrentMikeCamera].Position.vz << FRACBITS);

    Sint32 d = Utils_CrapDist(pos, cam_pos);
    if (d <= near) return FullVolume | (FullVolume << RightChannelShift);
    if (d >= far) return 0;

    vol = ((far - d) * FullVolume) / far;

    gte_SetRotMatrix(&MikeCamera[Camera_CurrentMikeCamera].View);

    CVector centre;
    centre.vx = (pos.vx >> FRACBITS) - MikeCamera[Camera_CurrentMikeCamera].Position.vx;
    centre.vy = (pos.vy >> FRACBITS) - MikeCamera[Camera_CurrentMikeCamera].Position.vy;
    centre.vz = (pos.vz >> FRACBITS) - MikeCamera[Camera_CurrentMikeCamera].Position.vz;

    gte_ldlvl(&centre);
    gte_rtir();
    gte_stlvl(&centre);

    if (!(centre.vx | centre.vz)) return vol | (vol << RightChannelShift);

    Sint16 heading = (QuarterTurn - ratan2(centre.vz, centre.vx)) & AngleMask;
    Uint32 behind = 0;
    if (heading > QuarterTurn && heading < 3 * QuarterTurn)
    {
        // A sound from behind is a sixteenth quieter.
        behind = RearChannel;
        vol -= vol >> 4;
    }

    Uint32 left;
    Uint32 right;
    if (heading < HalfTurn)
    {
        left = vol - ((vol * SinCosTable[heading].Sin) >> FRACBITS);
        right = vol;
    }
    else
    {
        left = vol;
        right = vol + ((vol * SinCosTable[heading].Sin) >> FRACBITS);
    }

    return left | (right << RightChannelShift) | behind;
}

/** Rise from 0 to Amplitude and back while Time goes from 0 to Period; 0 at any other time. */
Sint32 Utils_Pulse(Sint32 Time, Sint32 Period, Sint32 Amplitude)
{
    if (Time >= Period || Time < 0) return 0;

    Sint32 half = Period / 2;
    if (Time < half) return Time * Amplitude / half;
    return (Period - Time) * Amplitude / half;
}

/** Keep a number between two others, both included. */
void Utils_LimitRange(Sint32 &value, Sint32 lowest, Sint32 highest)
{
    if (value < lowest) value = lowest;
    if (value > highest) value = highest;
}
