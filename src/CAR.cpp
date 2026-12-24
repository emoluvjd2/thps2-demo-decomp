// CAR.cpp -- Traffic cars: driving along road nodes, honking at skaters in
// front, and knocking over skaters they hit.

#include "TYPES.h"
#include "CAR.h"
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
#include "SVIDEOINFO.h"
#include "M3DMATHS.h"
#include "SFX.h"
#include "OB.h"
#include "UTILS.h"
#include "TRIG.h"
#include "TRIGOBJECT.h"
#include "CVECTOROPS.h"
#include "ZEROVECTOR.h"
#include "LOCALTXT.h"
#include "GSKATER_STATE.h"

/**
 * Access one of the five packed words loaded into the GTE rotation registers.
 */
#define CAR_ROTATION_WORD(matrix, index) (((const Sint32 *)&(matrix))[index])

/** Named fixed-point and angle constants used by traffic-car simulation. */
enum {
    CAR_FIXED_ONE = 0x1000,
    CAR_FULL_TURN = 0x1000,
    CAR_HALF_TURN = 0x800,
    CAR_ANGLE_MASK = 0xFFF,
    CAR_MODEL_BOX_MARGIN = 20 * CAR_FIXED_ONE,
    CAR_VAN_HEIGHT = 70 * CAR_FIXED_ONE,
    CAR_CABLE_HEIGHT = 100 * CAR_FIXED_ONE,
    CAR_ROAD_HEIGHT = 110 * CAR_FIXED_ONE,
    CAR_MINIMUM_SPEED = 80 * CAR_FIXED_ONE,
    CAR_ACCELERATION = CAR_FIXED_ONE,
    CAR_OVERHEAD_Y_IMPULSE = 30 * CAR_FIXED_ONE,
    CAR_SIDE_Y_IMPULSE = 45 * CAR_FIXED_ONE,
    CAR_LAUNCH_Y_OFFSET = 45 * CAR_FIXED_ONE / 2,
    CAR_SOUND_VOLUME = 0x2000,
    CAR_TURN_SNAP_THRESHOLD = 128,
    CAR_RANDOM_SIDE_COUNT = 16,
};

/** Sound-table entries selected by car construction, impact, and horn use. */
enum ECarSound {
    CAR_SOUND_OVERHEAD_HIT = 0x28,
    CAR_SOUND_TAXI_HORN_FIRST = 0x6E,
    CAR_SOUND_TAXI_ENGINE = 0x71,
    CAR_SOUND_BODY_HIT = 0x72,
    CAR_SOUND_TAXI_IMPACT_FIRST = 0x73,
    CAR_SOUND_CABLE = 0x78,
    CAR_SOUND_POLICE_HORN = 0x7A,
    CAR_SOUND_POLICE_IMPACT_FIRST = 0x7D,
    CAR_SOUND_VAN_ENGINE = 0x81,
    CAR_SOUND_VAN_HORN = 0x82,
    CAR_SOUND_VAN_IMPACT = 0x83,
    CAR_SOUND_CABLE_ENGINE = 0x86,
    CAR_SOUND_MAR_ENGINE = 0xDD,
    CAR_SOUND_NONE = -1,
};

/** Return the magnitude of a signed scalar without introducing a branch. */
static inline Sint32 CarAbs(Sint32 value)
{
    Sint32 sign = value >> 31;
    return (value ^ sign) - sign;
}

// Prototypes
static void CollideWithSkater(CCar *pCar, CBruce *pSkater, const MATRIX &tm, Sint16 *pBox);
static void CollideWithSkaters(CCar *pCar);
static void HonkAtSkaters(CCar *pCar, CVector Front);

// Globals
Sint32 CarVol;

// Functions

/**
 * Construct a traffic car from its script entry.
 *
 * The subtype selects the model and looping engine sound. The car is attached
 * to the baddy list and placed at the first road segment linked from its node.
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
    case CAR_TYPE_TAXI:
        InitItem("c_taxi");
        mLoopingSound = SFX_PlayPos(CAR_SOUND_TAXI_ENGINE, mPos, 0);
        break;
    case CAR_TYPE_POLICE:
        mLoopingSoundUpdate = 0;
        InitItem("c_police");
        break;
    case CAR_TYPE_VAN:
        InitItem("c_van");
        mLoopingSound = SFX_PlayPos(CAR_SOUND_VAN_ENGINE, mPos, 0);
        break;
    case CAR_TYPE_CABLE:
        InitItem("c_cable");
        mLoopingSound = SFX_PlayPos(CAR_SOUND_CABLE_ENGINE, mPos, 0);
        break;
    case CAR_TYPE_KART:
        InitItem("c_kart");
        mLoopingSound = SFX_PlayPos(CAR_SOUND_VAN_ENGINE, mPos, 0);
        break;
    case CAR_TYPE_MAR:
        InitItem("c_mar");
        mLoopingSound = SFX_PlayPos(CAR_SOUND_MAR_ENGINE, mPos, 0);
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
    Trig_GetPosition(
        mPos,
        mCurrentRoadSegment);

    mPos.vy -= CAR_ROAD_HEIGHT;
}

/** Detach a traffic car from the global baddy list before CBaddy tears it down. */
CCar::~CCar()
{
    DeleteFrom(&BaddyList);
}

/**
 * Compute the shortest signed difference between two 12-bit angles.
 *
 * @param StartAngle Starting angle.
 * @param EndAngle Destination angle.
 * @return Wrapped difference in the half-open range [-2048, 2048).
 */
Sint32 GetDeltaAngle(Sint32 StartAngle, Sint32 EndAngle)
{
    Sint32 d = EndAngle - StartAngle;
    if (d < -CAR_HALF_TURN)
    {
        d += CAR_FULL_TURN;
    }
    if (d >= CAR_HALF_TURN)
    {
        d -= CAR_FULL_TURN;
    }
    return d;
}

/**
 * Collide with a single skater against the car's transformed model box.
 *
 * @param pCar  Car the skater may have hit.
 * @param pSkater  Skater to test.
 * @param tm Inverse car rotation used to transform the skater path.
 * @param pBox Six signed model limits, maximum then minimum for each axis.
 */
static void CollideWithSkater(CCar *pCar, CBruce *pSkater, const MATRIX &tm, Sint16 *pBox)
{
    if (pCar == pSkater->mIgnoreCar)
        return;
    if (pSkater->mInBail != 0 && pSkater->mPhysicsState != 0)
        return;
    // Skaters 500 or more units away, by the rough distance, are ignored.
    if (Utils_CrapDist(
            pSkater->mPos,
            pCar->mPos) >= 500)
        return;

    Sint32 OldX;
    Sint32 OldY;
    Sint32 OldZ;
    Sint32 NewX;
    Sint32 NewY;
    Sint32 NewZ;

    OldX = pSkater->mOldPos.vx -
        pCar->mPos.vx;
    OldY = pSkater->mOldPos.vy -
        pCar->mPos.vy;
    OldZ = pSkater->mOldPos.vz -
        pCar->mPos.vz;
    NewX = pSkater->mPos.vx -
        pCar->mPos.vx;
    NewY = pSkater->mPos.vy -
        pCar->mPos.vy;
    NewZ = pSkater->mPos.vz -
        pCar->mPos.vz;

    gte_ldrot0(CAR_ROTATION_WORD(tm, 0));
    gte_ldrot1(CAR_ROTATION_WORD(tm, 1));
    gte_ldrot2(CAR_ROTATION_WORD(tm, 2));
    gte_ldrot3(CAR_ROTATION_WORD(tm, 3));
    gte_ldrot4(CAR_ROTATION_WORD(tm, 4));

    VECTOR OldPos;
    OldX >>= 12;
    gte_ldir1(OldX);
    OldY >>= 12;
    gte_ldir2(OldY);
    OldZ >>= 12;
    gte_ldir3(OldZ);
    gte_rtir_sf0();
    gte_stlvnl(&OldPos);

    VECTOR Pos;
    NewX >>= 12;
    gte_ldir1(NewX);
    NewY >>= 12;
    gte_ldir2(NewY);
    NewZ >>= 12;
    gte_ldir3(NewZ);
    gte_rtir_sf0();
    gte_stlvnl(&Pos);

    Sint32 XMin = OldPos.vx;
    Sint32 XMax = Pos.vx;
    if (XMax < XMin)
    {
        Sint32 tmp = XMin;
        XMin = XMax;
        XMax = tmp;
    }
    XMin -= CAR_MODEL_BOX_MARGIN;
    XMax += CAR_MODEL_BOX_MARGIN;

    Sint32 YMin = OldPos.vy;
    Sint32 YMax = Pos.vy;
    if (YMax < YMin)
    {
        Sint32 tmp = YMin;
        YMin = YMax;
        YMax = tmp;
    }
    YMin -= CAR_MODEL_BOX_MARGIN;
    YMax += CAR_MODEL_BOX_MARGIN;

    Sint32 ZMin = OldPos.vz;
    Sint32 ZMax = Pos.vz;
    if (ZMax < ZMin)
    {
        Sint32 tmp = ZMin;
        ZMin = ZMax;
        ZMax = tmp;
    }
    ZMin -= CAR_MODEL_BOX_MARGIN;
    ZMax += CAR_MODEL_BOX_MARGIN;

    if (XMax < pBox[ModelXMin] * CAR_FIXED_ONE ||
        pBox[ModelXMax] * CAR_FIXED_ONE < XMin ||
        ZMax < pBox[ModelZMin] * CAR_FIXED_ONE ||
        pBox[ModelZMax] * CAR_FIXED_ONE < ZMin ||
        YMax < pBox[ModelYMin] * CAR_FIXED_ONE ||
        pBox[ModelYMax] * CAR_FIXED_ONE < YMin)
        return;

    Sint32 CarHeight = 0;
    if (pCar->mType == CAR_TYPE_VAN)
        CarHeight = CAR_VAN_HEIGHT;
    else if (pCar->mType == CAR_TYPE_CABLE)
        CarHeight = CAR_CABLE_HEIGHT;

    if (pSkater->mInBail == 0 &&
        pSkater->mPhysicsState == 1 &&
        CarHeight <
            pCar->mPos.vy -
            pSkater->mPos.vy)
    {
        pSkater->mVel.vx >>= 1;
        pSkater->mVel.vy >>= 1;
        pSkater->mVel.vz >>= 1;
        pSkater->mVel.vy -= CAR_OVERHEAD_Y_IMPULSE;

        pSkater->Vibrate(8, 1, 150);
        SFX_Grunt(pSkater);
        SFX_PlayX(CAR_SOUND_OVERHEAD_HIT, CAR_SOUND_VOLUME, 0);
        pSkater->Trick_Trick(GameText.pCarPlant, -1000, 0);
        Sint32 canSpawnBits = BitCount < 200;
        pSkater->mIgnoreCar = pCar;

        if (canSpawnBits)
        {
            pSkater->SetAnglesFromHeading();
            Bit_SetSparkTrajectory(
                pSkater->mAngles);

            CSVector cone;
            cone.vx = 450;
            cone.vy = 900;
            cone.vz = 0;
            Bit_SetSparkTrajectoryCone(cone);

            UseCacheForBits = 0;
            for (Sint32 i = 0; i < 20; i++)
            {
                new CGrindSpark(pSkater, ZeroVector, -40, CAR_FIXED_ONE, 5);
            }
            UseCacheForBits = 1;
        }
        return;
    }

    Sint32 t = Rnd(CAR_RANDOM_SIDE_COUNT) >> 3;
    switch (t)
    {
    case 0:
    {
        Sint32 vx = pCar->mVel.vx;
        Sint32 vz = pCar->mVel.vz;
        Sint32 absX = CarAbs(vx);
        Sint32 absZ = CarAbs(vz);
        if (absZ < absX)
        {
            vx += vx >> 1;
            Sint32 offset = Rnd(vx >> 1) + (vx >> 2);
            if ((Rnd(CAR_RANDOM_SIDE_COUNT) >> 3) != 0)
                offset = -offset;
            vz += offset;
        }
        else
        {
            vz += vz >> 1;
            Sint32 offset = Rnd(vz >> 1) + (vz >> 2);
            if ((Rnd(CAR_RANDOM_SIDE_COUNT) >> 3) != 0)
                offset = -offset;
            vx += offset;
        }
        pSkater->mVel.vx = vx;
        // Launch the skater vertically relative to the car's own vertical velocity.
        Sint32 carVelY = pCar->mVel.vy;
        pSkater->mVel.vz = vz;
        pSkater->mVel.vy = carVelY - CAR_LAUNCH_Y_OFFSET;
        break;
    }
    case 1:
    {
        Sint32 carVelX = pCar->mVel.vx;
        pSkater->mVel.vy = -CAR_SIDE_Y_IMPULSE;
        pSkater->mVel.vx = -carVelX >> 2;
        pSkater->mVel.vz =
            -pCar->mVel.vz >> 2;
        break;
    }
    }

    pSkater->mIgnoreCar = pCar;
    pSkater->Bail(SlowBailScript, DO_LIMIT);
    pSkater->BloodSplat(SkaterCarHitHook, 100);
    pSkater->Vibrate(12, 1, 255);
    SFX_Grunt(pSkater);
    SFX_PlayX(CAR_SOUND_BODY_HIT, CAR_SOUND_VOLUME, 0);

    /* Each car type has its own impact sound. */
    Sint32 carType = pCar->mType;
    carType -= CAR_TYPE_TAXI;
    switch (carType)
    {
    case CAR_TYPE_TAXI - CAR_TYPE_TAXI:
        SFX_PlayX(
            Rnd(4) + CAR_SOUND_TAXI_IMPACT_FIRST, CAR_SOUND_VOLUME, 0);
        break;
    case CAR_TYPE_POLICE - CAR_TYPE_TAXI:
        SFX_PlayX(
            Rnd(4) + CAR_SOUND_POLICE_IMPACT_FIRST, CAR_SOUND_VOLUME, 0);
        break;
    case CAR_TYPE_VAN - CAR_TYPE_TAXI:
        SFX_PlayX(CAR_SOUND_VAN_IMPACT, CAR_SOUND_VOLUME, 0);
        break;
    case CAR_TYPE_CABLE - CAR_TYPE_TAXI:
        SFX_PlayX(CAR_SOUND_CABLE, CAR_SOUND_VOLUME, 0);
        break;
    case CAR_TYPE_KART - CAR_TYPE_TAXI:
        SFX_PlayX(CAR_SOUND_VAN_IMPACT, CAR_SOUND_VOLUME, 0);
        break;
    case CAR_TYPE_MAR - CAR_TYPE_TAXI:
        SFX_PlayX(CAR_SOUND_NONE, CAR_SOUND_VOLUME, 0);
        break;
    }
}

/**
 * Check the car against every active skater, except during replay playback.
 *
 * @param pCar  Car to test.
 */
static void CollideWithSkaters(CCar *pCar)
{
    MATRIX tm;
    SModel *m;
    Sint16 *pBox;

    if ((GVInfo1.VideoMode != 2) && (GVInfo2.VideoMode != 2)) {
        m = PSXRegion[pCar->mRegion].ppModels[4];
        pBox = (Sint16 *)&m->Box;
        M3dMaths_TransposeMat(
            (Uint16 *)&pCar->mTransform,
            (Uint16 *)&tm);
        CollideWithSkater(pCar, GSkater[0], tm, pBox);
        if (GSkater[1] != 0) {
            CollideWithSkater(pCar, GSkater[1], tm, pBox);
        }
    }
    return;
}

/**
 * Sounds the car horn when a skater enters the wedge in front of the car.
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

    if (GVInfo1.VideoMode == 2)
        return;
    if (GVInfo2.VideoMode == 2)
        return;

    Sint32 Skater = 0;
    if (GNumberOfPlayers > 0)
    {
        CBruce **ppSkater = GSkater;
        for (; Skater < GNumberOfPlayers; ppSkater++, Skater++)
        {
            if ((Sint32)Utils_CrapDist(pCar->mPos, ((*ppSkater)->mPos)) < 2000)
            {
                Sint32 LeftZ = Front.vz;
                Sint32 VecX = (*ppSkater)->mPos.vx -
                    pCar->mPos.vx;
                Sint32 VecZ = (*ppSkater)->mPos.vz -
                    pCar->mPos.vz;
                Sint32 RightX;
                if (Mips_DotProd2Sign(
                        Front.vx - LeftZ, VecX, Front.vx + LeftZ, VecZ) > 0)
                {
                    RightX = Front.vz + Front.vx;
                    if (Mips_DotProd2Sign(RightX, VecX, Front.vz - Front.vx, VecZ) > 0)
                    {
                        Honk = 1;
                        break;
                    }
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
            case CAR_TYPE_TAXI:
                SFX_PlayX(
                    Rnd(3) + CAR_SOUND_TAXI_HORN_FIRST,
                    CAR_SOUND_VOLUME, 0);
                break;
            case CAR_TYPE_POLICE:
                SFX_PlayX(CAR_SOUND_POLICE_HORN, CAR_SOUND_VOLUME, 0);
                break;
            case CAR_TYPE_VAN:
                SFX_PlayX(CAR_SOUND_VAN_HORN, CAR_SOUND_VOLUME, 0);
                break;
            case CAR_TYPE_CABLE:
                SFX_PlayX(CAR_SOUND_CABLE, CAR_SOUND_VOLUME, 0);
                break;
            case CAR_TYPE_KART:
                SFX_PlayX(CAR_SOUND_VAN_HORN, CAR_SOUND_VOLUME, 0);
                break;
            case CAR_TYPE_MAR:
                SFX_PlayX(CAR_SOUND_NONE, CAR_SOUND_VOLUME, 0);
                break;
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
 * Advances a traffic car along the linked road-node graph.  The car retains
 * any movement left after crossing a segment, rebuilds its velocity for the
 * next segment, eases its speed near a node, and turns its body toward the
 * resulting road direction before testing whether it should sound its horn.
 */
void CCar::AI()
{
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
    Sint32 FirstTimeThroughLoop;

    if (this->mLoopingSoundUpdate != -1)
    {
        Uint32 loopingSound = this->mLoopingSound;
        if (loopingSound != 0)
        {
            Sint32 remainder = XFrames % this->mLoopingSoundUpdate;
            Sint32 t = SFXLEVEL;
            SFXLEVEL = SFXLEVEL * CarVol / 100;
            if (remainder == 0)
            {
                SFX_ModifyPos(
                    loopingSound,
                    this->mPos, 0);
            }
            SFXLEVEL = t;
        }
    }

    FirstTimeThroughLoop = 1;
    M3d_BuildTransform(this);
    CollideWithSkaters(this);

    do
    {
        Uint16 *links =
            Trig_GetLinksPointer(this->mCurrentRoadSegment);
        NextSegment = links[1];

        Trig_GetPosition(SegStart, this->mCurrentRoadSegment);
        SegStart.vy -= CAR_ROAD_HEIGHT;
        Trig_GetPosition(SegEnd, NextSegment);
        SegEnd.vy -= CAR_ROAD_HEIGHT;

        SegDir = SegEnd - SegStart;
        M3dUtils_NormaliseVector(&SegDir);

        if (FirstTimeThroughLoop)
        {
            FirstTimeThroughLoop = 0;
            Speed = InitialSpeed = Mips_CVecDotProd(
                &SegDir, &(this->mVel));
            if (Speed < 0)
            {
                Speed = 0;
            }
            if (Speed < CAR_MINIMUM_SPEED)
            {
                Speed += CAR_ACCELERATION;
            }

            this->mVel.vx =
                Mips_FixMul(SegDir.vx, Speed);
            this->mVel.vy =
                Mips_FixMul(SegDir.vy, Speed);
            this->mVel.vz =
                Mips_FixMul(SegDir.vz, Speed);
        }
        else
        {
            this->mVel.vx =
                Mips_FixMul(SegDir.vx, InitialSpeed);
            this->mVel.vy =
                Mips_FixMul(SegDir.vy, InitialSpeed);
            this->mVel.vz =
                Mips_FixMul(SegDir.vz, InitialSpeed);
        }

        MajorAxis = 0;
        if (CarAbs(SegDir.vy) > CarAbs(SegDir.vx))
        {
            MajorAxis = 1;
            if (CarAbs(SegDir.vy) < CarAbs(SegDir.vz))
            {
                MajorAxis = 2;
            }
        }
        else
        {
            if (CarAbs(SegDir.vx) < CarAbs(SegDir.vz))
            {
                MajorAxis = 2;
            }
        }

        switch (MajorAxis)
        {
        case 0:
            Length = ((SegEnd.vx - SegStart.vx) / SegDir.vx) << 12;
            t = ((this->mPos.vx - SegStart.vx) /
                 SegDir.vx) << 12;
            break;

        case 1:
            Length = ((SegEnd.vy - SegStart.vy) / SegDir.vy) << 12;
            t = ((this->mPos.vy - SegStart.vy) /
                 SegDir.vy) << 12;
            break;

        case 2:
            Length = ((SegEnd.vz - SegStart.vz) / SegDir.vz) << 12;
            t = ((this->mPos.vz - SegStart.vz) /
                 SegDir.vz) << 12;
            break;
        }

        if (Length - (Length >> 4) < t)
        {
            Speed -= Speed >> 4;
            this->mVel.vx -=
                this->mVel.vx >> 4;
            this->mVel.vy -=
                this->mVel.vy >> 4;
            this->mVel.vz -=
                this->mVel.vz >> 4;
        }

        t += Speed;
        if (t >= 0 && t <= Length)
        {
            this->mPos.vx +=
                Mips_FixMul(SegDir.vx, Speed);
            this->mPos.vy +=
                Mips_FixMul(SegDir.vy, Speed);
            this->mPos.vz +=
                Mips_FixMul(SegDir.vz, Speed);
            RemainingSpeed = 0;
        }
        else
        {
            Trig_GetLinksPointer(NextSegment);
            RemainingSpeed = t - Length;
            this->mCurrentRoadSegment = NextSegment;
            this->mPos = SegEnd;
        }

    } while ((Speed = RemainingSpeed) != 0);

    Sint32 TargetAngle = ratan2(-SegDir.vx, -SegDir.vz) & CAR_ANGLE_MASK;
    Sint32 d = GetDeltaAngle(
        this->mAngles.vy, TargetAngle);
    if (CarAbs(d) < CAR_TURN_SNAP_THRESHOLD)
    {
        this->mAngles.vy = TargetAngle;
    }
    else
    {
        this->mAngles.vy =
            (this->mAngles.vy + (d >> 2)) &
            CAR_ANGLE_MASK;
    }

    TargetAngle = ratan2(SegDir.vy, CAR_FIXED_ONE) & CAR_ANGLE_MASK;
    d = GetDeltaAngle(
        this->mAngles.vx, TargetAngle);
    if (CarAbs(d) < CAR_TURN_SNAP_THRESHOLD)
    {
        this->mAngles.vx = TargetAngle;
    }
    else
    {
        this->mAngles.vx =
            (this->mAngles.vx + (d >> 3)) &
            CAR_ANGLE_MASK;
    }

    HonkAtSkaters(this, SegDir);
}

/**
 * Accept a scripted car command; traffic cars ignore every command.
 *
 * @param command Command identifier.
 * @return One to report that the command was handled.
 */
Sint32 CCar::ExecuteCommand(Uint16 command)
{
    return 1;
}
