// CAR.cpp -- Traffic cars: driving along road nodes, honking at skaters in
// front, and knocking over skaters they hit.

#include "TYPES.h"
#include "CAR.h"
#include "PLATFORM.h"
#include "MAIN.h"
#include "CITEM.h"
#include "MECH.h"
#include "MIPS.h"
#include "M3D.h"
#include "M3DUTILS.h"
#include "CBODY.h"
#include "CSUPER.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "SMODEL.h"
#include "MODELBOUNDS.h"
#include "PSXREGION.h"
#include <INLINE_C.H>
#include "gte_extensions.h"
#include "BADDY.h"
#include "CBADDY.h"
#include "BIT.h"

#include "CBIT.h"
#include "CGRINDSPARK.h"

#include "BAIL.h"

#include "CBRUCE.h"
#include "SKATERHOOKS.h"
#include "CCAR.h"
#include "VIDEO.h"
#include "M3DMATHS.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "OB.h"
#include "PAD.h"
#include "UTILS.h"
#include "TRIG.h"
#include "TRIGOBJECT.h"
#include "CVECTOROPS.h"
#include "ZEROVECTOR.h"
#include "LOCALTXT.h"
#include "SKATERVAB.h"

/** Angles, sizes, speeds and pushes of the cars. */
enum {
    CAR_TALL_HEIGHT = 100 * ONE,
    TAXI_GROUND_OFFSET = 110 * ONE,
    CAR_MINIMUM_SPEED = 80 * ONE,
    CAR_ACCELERATION = ONE,
    JUMP_BOOST = 30 * ONE,
    CAR_BUS_Y_IMPULSE = 20 * ONE,
    BULL_IMPACT_UPLIFT = 100 * ONE,
    CAR_LAUNCH_Y_OFFSET = 45 * ONE / 2,
    CAR_TURN_SNAP_THRESHOLD = 128,
};

/** Rough distances within which a car can hit a skater, and within which it honks at one. */
enum { CAR_HIT_RANGE = 1000, HONK_DIST = 2000 };

/** Axis along which a car covers most of the way to its next node. */
enum { AXIS_X, AXIS_Y, AXIS_Z };

/** Engines, horns and hits of the cars. */
enum ECarSound {
    SND_TAXIHORN = 0x6E,
    SND_TAXIHORN2 = 0x6F,
    SND_TAXIHORN3 = 0x70,
    SND_TAXI2 = 0x71,
    SND_CARHIT1 = 0x72,
    SND_CABDRIVER1 = 0x73,
    SND_DINGDING = 0x78,
    SND_SIREN1 = 0x7A,
    SND_COP1 = 0x7D,
    SND_CABLECAR1B = 0x86,
    SND_EUROSIREN = 0xDD,
    SND_SUBWAYHORN = 0xFB,
    SND_JOEL1 = 0x105,
    SND_KARTHONK = 0x110,
    SND_KART = 0x111,
    SND_KARTHONK2 = 0x11E,
    SND_BUS = 0x121,
    SND_BUSHONK1 = 0x122,
    SND_BUSHONK2 = 0x123,
    SND_BUSSPEED1 = 0x124,
    SND_BULLLOOP = 0x145,
    SND_BULLROAR1 = 0x148,
    SND_BULLROAR2 = 0x149,
    SND_HITBULL1 = 0x14A,
    SND_BULLPLANT = 0x14C,
};

static void CollideWithSkater(CCar *pCar, CBruce *pSkater, const MATRIX &tm, Sint16 *pBox);
static void CollideWithSkaters(CCar *pCar);
static void HonkAtSkaters(CCar *pCar, CVector Front);

/** Loudness of the engines, in percent. */
Sint32 CarVol;

/**
 * Construct a traffic car from its script entry.
 *
 * The subtype selects the model and the looping engine sound, which the police
 * car does not have. The car is attached to the baddy list and placed above the
 * first road node linked from its own node.
 *
 * @param pInfo Serialized position and angle data.
 * @param NodeIndex Index of the car's trigger node in OffsetList.
 * @param Type Traffic-car subtype.
 */
CCar::CCar(Sint16 *pInfo, Sint32 NodeIndex, Sint32 Type)
{
    mType = Type;
    mLoopingSoundUpdate = 1;

    switch (Type)
    {
    case CAR_TAXI:
        InitItem("c_taxi");
        mLoopingSound = SFX_PlayPos(SND_TAXI2, mPos, 0);
        break;
    case CAR_POLICE:
        mLoopingSoundUpdate = 0;
        InitItem("c_police");
        break;
    case CAR_BUS:
        InitItem("c_bus");
        mLoopingSound = SFX_PlayPos(SND_BUS, mPos, 0);
        break;
    case CAR_CABLE:
        InitItem("c_cable");
        mLoopingSound = SFX_PlayPos(SND_CABLECAR1B, mPos, 0);
        break;
    case CAR_KART:
        InitItem("c_kart");
        mLoopingSound = SFX_PlayPos(SND_KART, mPos, 0);
        break;
    case CAR_MAR:
        InitItem("c_mar");
        mLoopingSound = SFX_PlayPos(SND_EUROSIREN, mPos, 0);
        break;
    case CAR_BUL:
        InitItem("c_bull");
        mLoopingSound = SFX_PlayPos(SND_BULLLOOP, mPos, 0);
        break;
    case CAR_GULL:
        InitItem("c_gull");
        mLoopingSound = SFX_PlayPos(SFX_UNKNOWN, mPos, 0);
        break;
    }

    if (mLoopingSoundUpdate != 0)
    {
        SFX_ModifyVol(mLoopingSound, 0, 0);
    }

    CarVol = 300;
    AttachTo(&BaddyList);
    SetAnimSpeed(CSuper::AnimationFrameUnit);
    CycleAnim(0, 1);

    mGroundToOrigin = 52;
    mOriginToEye = 32;
    mHealth = 60;
    Sint16 *pos = SquirtPos(pInfo);
    SquirtAngles(pos);

    mNode = NodeIndex;
    Uint16 *links = Trig_GetLinksPointer(NodeIndex);
    mCurrentRoadSegment = links[1];
    Trig_GetPosition(mPos, mCurrentRoadSegment);

    mPos.vy -= TAXI_GROUND_OFFSET;
}

/** Take the car out of the list of baddies. */
CCar::~CCar()
{
    DeleteFrom(&BaddyList);
}

/**
 * Compute the shortest signed difference between two 12-bit angles.
 *
 * @param StartAngle Starting angle.
 * @param EndAngle Destination angle.
 * @return Wrapped difference in the half-open range from minus to plus half a turn.
 */
Sint32 GetDeltaAngle(Sint32 StartAngle, Sint32 EndAngle)
{
    Sint32 d = EndAngle - StartAngle;
    if (d < -HalfTurn)
    {
        d += FullTurn;
    }
    if (d >= HalfTurn)
    {
        d -= FullTurn;
    }
    return d;
}

/**
 * Let a skater run into the car if his way since the last frame touches the box
 * around it.  A skater in the air above the car jumps off it with a plant
 * trick.  Any other one is thrown off his feet, in a way that depends on the
 * kind of car.  The car cannot hit a skater who is in the air during a bail, or
 * one it has just hit.
 *
 * @param pCar  Car the skater may have hit.
 * @param pSkater  Skater to test.
 * @param tm Turns the way of the skater into the space of the car.
 * @param pBox Largest and smallest X, Y and Z of the car's model.
 */
static void CollideWithSkater(CCar *pCar, CBruce *pSkater, const MATRIX &tm, Sint16 *pBox)
{
    if (pCar == pSkater->mIgnoreCar) return;
    // Skaters out of range, by the rough distance, are ignored.
    if ((pSkater->mInBail == 0 || pSkater->mPhysicsState == PHYSICS_ON_GROUND) && Utils_CrapDist(pSkater->mPos, pCar->mPos) < CAR_HIT_RANGE)
    {
        VECTOR OldPos;
        VECTOR Pos;
        Sint32 OldX = pSkater->mOldPos.vx - pCar->mPos.vx;
        Sint32 OldY = pSkater->mOldPos.vy - pCar->mPos.vy;
        Sint32 OldZ = pSkater->mOldPos.vz - pCar->mPos.vz;
        Sint32 NewX = pSkater->mPos.vx - pCar->mPos.vx;
        Sint32 NewY = pSkater->mPos.vy - pCar->mPos.vy;
        Sint32 NewZ = pSkater->mPos.vz - pCar->mPos.vz;
        Sint32 XMin;
        Sint32 XMax;
        Sint32 YMin;
        Sint32 YMax;
        Sint32 ZMin;
        Sint32 ZMax;
        Sint32 tmp;

        gte_ldrot0(PACKED_WORD(tm, 0));
        gte_ldrot1(PACKED_WORD(tm, 1));
        gte_ldrot2(PACKED_WORD(tm, 2));
        gte_ldrot3(PACKED_WORD(tm, 3));
        gte_ldrot4(PACKED_WORD(tm, 4));

        gte_ldir1(OldX >> FRACBITS);
        gte_ldir2(OldY >> FRACBITS);
        gte_ldir3(OldZ >> FRACBITS);
        gte_rtir_sf0();
        gte_stlvnl(&OldPos);

        gte_ldir1(NewX >> FRACBITS);
        gte_ldir2(NewY >> FRACBITS);
        gte_ldir3(NewZ >> FRACBITS);
        gte_rtir_sf0();
        gte_stlvnl(&Pos);

        XMin = OldPos.vx;
        XMax = Pos.vx;
        if (XMax < XMin)
        {
            tmp = XMin;
            XMin = XMax;
            XMax = tmp;
        }
        XMin -= BOX_EXTENSION;
        XMax += BOX_EXTENSION;

        YMin = OldPos.vy;
        YMax = Pos.vy;
        if (YMax < YMin)
        {
            tmp = YMin;
            YMin = YMax;
            YMax = tmp;
        }
        YMin -= BOX_EXTENSION;
        YMax += BOX_EXTENSION;

        ZMin = OldPos.vz;
        ZMax = Pos.vz;
        if (ZMax < ZMin)
        {
            tmp = ZMin;
            ZMin = ZMax;
            ZMax = tmp;
        }
        ZMin -= BOX_EXTENSION;
        ZMax += BOX_EXTENSION;

        if (XMax >= pBox[ModelXMin] * ONE && pBox[ModelXMax] * ONE >= XMin)
        {
            if (ZMax >= pBox[ModelZMin] * ONE && pBox[ModelZMax] * ONE >= ZMin)
            {
                if (YMax >= pBox[ModelYMin] * ONE && pBox[ModelYMax] * ONE >= YMin)
                {
                    Sint32 CarHeight = 0;
                    if (pCar->mType == CAR_BUS || pCar->mType == CAR_CABLE) CarHeight = CAR_TALL_HEIGHT;

                    if (pSkater->mInBail == 0 && pSkater->mPhysicsState == PHYSICS_IN_AIR && pCar->mPos.vy - pSkater->mPos.vy > CarHeight)
                    {
                        pSkater->mVel.vx >>= 1;
                        pSkater->mVel.vy >>= 1;
                        pSkater->mVel.vz >>= 1;
                        pSkater->mVel.vy -= JUMP_BOOST;

                        pSkater->Vibrate(8, LargeMotor, 150);
                        SFX_Grunt(pSkater);
                        if (pCar->mType == CAR_BUL)
                        {
                            SFX_PlayX(SND_BULLPLANT, NormalSoundVolume, 0);
                            SFX_PlayX(SND_CROWDCHEER, NormalSoundVolume, 0);
                            pSkater->Trick_Trick(GameText.pBullPlant, -2000, SpinOpen);
                        }
                        else
                        {
                            SFX_PlayX(SND_SMACKMETAL, NormalSoundVolume, 0);
                            if (pCar->mType == CAR_BUS)
                                pSkater->Trick_Trick(GameText.pBusPlant, -1000, SpinOpen);
                            else if (pCar->mType == CAR_CABLE)
                                pSkater->Trick_Trick(GameText.pTrainPlant, -1000, SpinOpen);
                            else
                                pSkater->Trick_Trick(GameText.pCarPlant, -1000, SpinOpen);
                        }
                        pSkater->mIgnoreCar = pCar;

                        if (BitCount < MaxBitsForEffects)
                        {
                            pSkater->SetAnglesFromHeading();
                            Bit_SetSparkTrajectory(pSkater->mAngles);

                            CSVector cone;
                            cone.vx = GrindSparkPitchCone;
                            cone.vy = GrindSparkYawCone;
                            cone.vz = 0;
                            Bit_SetSparkTrajectoryCone(cone);

                            UseCacheForBits = 0;
                            for (Sint32 i = 0; i < 20; i++)
                            {
                                CGrindSpark *pSpark = new CGrindSpark(pSkater, ZeroVector, GrindSparkSpeed, GrindSparkGravity, GrindSparkLife);
                            }
                            UseCacheForBits = 1;
                        }
                    }
                    else
                    {
                        switch (pCar->mType)
                        {
                        case CAR_BUS:
                            // A bus throws the skater ahead of it and to one side.
                            pSkater->mVel.vx = pCar->mVel.vx * 4 / 3;
                            pSkater->mVel.vy = -CAR_BUS_Y_IMPULSE;
                            pSkater->mVel.vz = pCar->mVel.vz * 4 / 3;
                            if (Rnd(2))
                            {
                                pSkater->mVel.vx += pCar->mVel.vz / 2;
                                pSkater->mVel.vz -= pCar->mVel.vx / 2;
                            }
                            else
                            {
                                pSkater->mVel.vx -= pCar->mVel.vz / 2;
                                pSkater->mVel.vz += pCar->mVel.vx / 2;
                            }
                            pSkater->Bail(SlowBailScript, DONT_LIMIT);
                            SFX_PlayX(SND_CARHIT1, NormalSoundVolume, 0);
                            break;
                        case CAR_BUL:
                            // The bull tosses the skater up and back over itself.
                            pSkater->mVel.vx = -pCar->mVel.vx >> 2;
                            pSkater->mVel.vy = Abs(pSkater->mVel.vy) - BULL_IMPACT_UPLIFT;
                            pSkater->mVel.vz = -pCar->mVel.vz >> 2;
                            SFX_PlayX(SFX_UNKNOWN, NormalSoundVolume, 0);
                            pSkater->Bail(SlowBailScript, DONT_LIMIT);
                            break;

                        default:
                        {
                            Sint32 vx = pCar->mVel.vx;
                            Sint32 vz = pCar->mVel.vz;
                            if (Abs(vx) > Abs(vz))
                            {
                                vx += vx >> 1;
                                // Push the skater to one side or the other as well.
                                Sint32 t = Rnd(vx >> 1) + (vx >> 2);
                                if (Rnd(16) >> 3) t = -t;
                                vz += t;
                            }
                            else
                            {
                                vz += vz >> 1;
                                Sint32 t = Rnd(vz >> 1) + (vz >> 2);
                                if (Rnd(16) >> 3) t = -t;
                                vx += t;
                            }
                            pSkater->mVel.vx = vx;
                            // Launch the skater relative to the car's own vertical velocity.
                            pSkater->mVel.vy = pCar->mVel.vy - CAR_LAUNCH_Y_OFFSET;
                            pSkater->mVel.vz = vz;
                            pSkater->Bail(SlowBailScript, DONT_LIMIT);
                            SFX_PlayX(SND_CARHIT1, NormalSoundVolume, 0);
                            break;
                        }
                        }

                        pSkater->mIgnoreCar = pCar;
                        pSkater->BloodSplat(SKATER_PELVIS_BLOOD_HOOK, 100);
                        pSkater->Vibrate(12, LargeMotor, 255);
                        SFX_Grunt(pSkater);

                        // The driver, the bell or the bull is heard as well.
                        switch (pCar->mType)
                        {
                        case CAR_TAXI: SFX_PlayX(Rnd(4) + SND_CABDRIVER1, NormalSoundVolume, 0); break;
                        case CAR_POLICE: SFX_PlayX(Rnd(4) + SND_COP1, NormalSoundVolume, 0); break;
                        case CAR_BUS: SFX_PlayX(Rnd(2) + SND_BUSSPEED1, NormalSoundVolume, 0); break;
                        case CAR_CABLE: SFX_PlayX(SND_DINGDING, NormalSoundVolume, 0); break;
                        case CAR_KART: SFX_PlayX(Rnd(4) + SND_JOEL1, NormalSoundVolume, 0); break;
                        case CAR_BUL:
                            SFX_PlayX(Rnd(2) + SND_HITBULL1, NormalSoundVolume, 0);
                            SFX_PlayX(SND_CROWDOW, NormalSoundVolume, 0);
                            break;
                        case CAR_MAR:
                        case CAR_GULL: SFX_PlayX(SFX_UNKNOWN, NormalSoundVolume, 0); break;
                        }
                    }
                }
            }
        }
    }
}

/**
 * Check the car against every active skater, except during replay playback.
 * The collision box is that of the car's model with the largest ground area.
 *
 * @param pCar  Car to test.
 */
static void CollideWithSkaters(CCar *pCar)
{
    if (Video_Playing()) return;

    MATRIX tm;
    Sint16 *pBox;
    Sint32 MaxArea = 0;
    Sint32 NumParts = PSXRegion[pCar->mRegion].NumParts;

    for (Sint32 i = 0; i < NumParts; i++)
    {
        SModel *m = PSXRegion[pCar->mRegion].ppModels[i];
        Sint16 *pModelBox = (Sint16 *)&m->Box;
        Sint32 Area = Abs(pModelBox[ModelXMax] - pModelBox[ModelXMin]) * Abs(pModelBox[ModelZMax] - pModelBox[ModelZMin]);
        if (Area > MaxArea)
        {
            MaxArea = Area;
            pBox = pModelBox;
        }
    }

    M3dMaths_TransposeMat((Uint16 *)&pCar->mTransform, (Uint16 *)&tm);
    CollideWithSkater(pCar, GSkater[0], tm, pBox);
    if (GSkater[1] != 0) CollideWithSkater(pCar, GSkater[1], tm, pBox);
}

/**
 * Sounds the car horn when a skater enters the wedge in front of the car, which
 * reaches 45 degrees to each side.
 *
 * The lock prevents the horn from repeatedly sounding while a skater remains
 * in range; it is cleared after every skater leaves the wedge.
 *
 * @param pCar Car whose position, type, and horn lock are tested.
 * @param Front Forward vector defining the horn's detection wedge.
 */
static void HonkAtSkaters(CCar *pCar, CVector Front)
{
    Sint32 Honk = 0;

    if (Video_Playing()) return;

    for (Sint32 Skater = 0; Skater < GNumberOfPlayers; Skater++)
    {
        Sint32 Distance = Utils_CrapDist(pCar->mPos, GSkater[Skater]->mPos);
        if (Distance < HONK_DIST)
        {
            Sint32 LeftX = -Front.vz;
            Sint32 LeftZ = Front.vx;
            Sint32 VecX = GSkater[Skater]->mPos.vx - pCar->mPos.vx;
            Sint32 VecZ = GSkater[Skater]->mPos.vz - pCar->mPos.vz;
            if (Mips_DotProd2Sign(LeftX + Front.vx, VecX, LeftZ + Front.vz, VecZ) > 0)
            {
                Sint32 RightX = Front.vz;
                Sint32 RightZ = -Front.vx;
                if (Mips_DotProd2Sign(RightX + Front.vx, VecX, RightZ + Front.vz, VecZ) > 0)
                {
                    Honk = 1;
                    break;
                }
            }
        }
    }

    if (Honk)
    {
        if (pCar->mHonkLock == 0)
        {
            switch (pCar->mType)
            {
            case CAR_TAXI:
                switch (Rnd(3))
                {
                case 0: SFX_PlayX(SND_TAXIHORN, NormalSoundVolume, 0); break;
                case 1: SFX_PlayX(SND_TAXIHORN2, NormalSoundVolume, 0); break;
                case 2: SFX_PlayX(SND_TAXIHORN3, NormalSoundVolume, 0); break;
                }
                break;
            case CAR_POLICE: SFX_PlayX(SND_SIREN1, NormalSoundVolume, 0); break;
            case CAR_BUS:
                if (Rnd(2))
                    SFX_PlayX(SND_BUSHONK2, NormalSoundVolume, 0);
                else
                    SFX_PlayX(SND_BUSHONK1, NormalSoundVolume, 0);
                break;
            case CAR_CABLE: SFX_PlayX(SND_SUBWAYHORN, NormalSoundVolume, 0); break;
            case CAR_KART:
                if (Rnd(2))
                    SFX_PlayX(SND_KARTHONK2, NormalSoundVolume, 0);
                else
                    SFX_PlayX(SND_KARTHONK, NormalSoundVolume, 0);
                break;
            case CAR_BUL:
                if (Rnd(2))
                    SFX_PlayX(SND_BULLROAR2, NormalSoundVolume, 0);
                else
                    SFX_PlayX(SND_BULLROAR1, NormalSoundVolume, 0);
                break;
            case CAR_MAR:
            case CAR_GULL: SFX_PlayX(SFX_UNKNOWN, NormalSoundVolume, 0); break;
            }
            pCar->mHonkLock = 1;
        }
    }
    else
    {
        pCar->mHonkLock = 0;
    }
}

/**
 * Drives a car along the linked road nodes for one frame.  The car speeds up to
 * CAR_MINIMUM_SPEED and slows down on the last sixteenth of a segment.  Movement
 * left at the end of a segment goes on along the next one.  The car hits skaters
 * in its way, turns toward the direction of the road and honks at skaters ahead.
 */
void CCar::AI()
{
    if (mLoopingSoundUpdate != NoLoopingSoundUpdate && mLoopingSound != 0)
    {
        Sint32 t = SFXLEVEL;
        SFXLEVEL = SFXLEVEL * CarVol / 100;
        if (XFrames % mLoopingSoundUpdate == 0)
        {
            SFX_ModifyPos(mLoopingSound, mPos, 0);
        }
        SFXLEVEL = t;
    }

    CVector SegStart;
    CVector SegEnd;
    CVector SegDir;
    Sint32 Speed;
    Sint32 InitialSpeed;
    Sint32 RemainingSpeed;
    Sint32 NextSegment;
    Sint32 Length;
    Sint32 t;
    Sint32 MajorAxis;
    Sint32 FirstTimeThroughLoop = 1;
    M3d_BuildTransform(this);
    CollideWithSkaters(this);

    do
    {
        NextSegment = Trig_GetLinksPointer(mCurrentRoadSegment)[1];

        Trig_GetPosition(SegStart, mCurrentRoadSegment);
        SegStart.vy -= TAXI_GROUND_OFFSET;
        Trig_GetPosition(SegEnd, NextSegment);
        SegEnd.vy -= TAXI_GROUND_OFFSET;

        SegDir = SegEnd - SegStart;
        M3dUtils_NormaliseVector(&SegDir);

        if (FirstTimeThroughLoop)
        {
            FirstTimeThroughLoop = 0;
            InitialSpeed = Mips_CVecDotProd(&SegDir, &mVel);
            Speed = InitialSpeed;
            if (Speed < 0)
            {
                Speed = 0;
            }
            if (Speed < CAR_MINIMUM_SPEED)
            {
                Speed += CAR_ACCELERATION;
            }

            mVel.vx = Mips_FixMul(SegDir.vx, Speed);
            mVel.vy = Mips_FixMul(SegDir.vy, Speed);
            mVel.vz = Mips_FixMul(SegDir.vz, Speed);
        }
        else
        {
            mVel.vx = Mips_FixMul(SegDir.vx, InitialSpeed);
            mVel.vy = Mips_FixMul(SegDir.vy, InitialSpeed);
            mVel.vz = Mips_FixMul(SegDir.vz, InitialSpeed);
        }

        MajorAxis = AXIS_X;
        if (Abs(SegDir.vy) > Abs(SegDir.vx))
        {
            MajorAxis = AXIS_Y;
            if (Abs(SegDir.vz) > Abs(SegDir.vy)) MajorAxis = AXIS_Z;
        }
        else if (Abs(SegDir.vz) > Abs(SegDir.vx))
        {
            MajorAxis = AXIS_Z;
        }

        switch (MajorAxis)
        {
        case AXIS_X:
            Length = ((SegEnd.vx - SegStart.vx) / SegDir.vx) << FRACBITS;
            t = ((mPos.vx - SegStart.vx) / SegDir.vx) << FRACBITS;
            break;

        case AXIS_Y:
            Length = ((SegEnd.vy - SegStart.vy) / SegDir.vy) << FRACBITS;
            t = ((mPos.vy - SegStart.vy) / SegDir.vy) << FRACBITS;
            break;

        case AXIS_Z:
            Length = ((SegEnd.vz - SegStart.vz) / SegDir.vz) << FRACBITS;
            t = ((mPos.vz - SegStart.vz) / SegDir.vz) << FRACBITS;
            break;
        }

        if (Length - (Length >> 4) < t)
        {
            Speed -= Speed >> 4;
            mVel.vx -= mVel.vx >> 4;
            mVel.vy -= mVel.vy >> 4;
            mVel.vz -= mVel.vz >> 4;
        }

        t += Speed;
        if (t >= 0 && t <= Length)
        {
            mPos.vx += Mips_FixMul(SegDir.vx, Speed);
            mPos.vy += Mips_FixMul(SegDir.vy, Speed);
            mPos.vz += Mips_FixMul(SegDir.vz, Speed);
            RemainingSpeed = 0;
        }
        else
        {
            // The links of the next node are looked up, but not used.
            Trig_GetLinksPointer(NextSegment);
            RemainingSpeed = t - Length;
            mCurrentRoadSegment = NextSegment;
            mPos = SegEnd;
        }

        Speed = RemainingSpeed;
    } while (RemainingSpeed != 0);

    Sint32 TargetAngle = ratan2(-SegDir.vx, -SegDir.vz) & AngleMask;
    Sint32 d = GetDeltaAngle(mAngles.vy, TargetAngle);
    if (Abs(d) < CAR_TURN_SNAP_THRESHOLD)
    {
        mAngles.vy = TargetAngle;
    }
    else
    {
        mAngles.vy = (mAngles.vy + (d >> 2)) & AngleMask;
    }

    TargetAngle = ratan2(SegDir.vy, ONE) & AngleMask;
    d = GetDeltaAngle(mAngles.vx, TargetAngle);
    if (Abs(d) < CAR_TURN_SNAP_THRESHOLD)
    {
        mAngles.vx = TargetAngle;
    }
    else
    {
        mAngles.vx = (mAngles.vx + (d >> 3)) & AngleMask;
    }

    HonkAtSkaters(this, SegDir);
}

/** Ignore a command of the level's script, and report it as carried out. */
Sint32 CCar::ExecuteCommand(Uint16 command)
{
    return 1;
}
