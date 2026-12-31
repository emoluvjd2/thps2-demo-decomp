// TRIG.cpp -- Level triggers: loads the TRG file of a level, makes what its nodes
// stand for, and runs the lists of commands of its command points and restarts.

#include "TYPES.h"
#include "globals.h"
#include "CITEM.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "RAIL.h"
#include "CAMPT.h"
#include "EDITORGLOBAL.h"
#include "MAIN.h"
#include "BADDY.h"
#include "CBADDY.h"
#include "MECH.h"
#include "M3D.h"
#include "TRIGSTATE.h"
#include "CURRENTOBJFILE.h"
#include "CURRENTGAMELEVEL.h"
#include "BODYLISTS.h"
#include "VIDEOINFO.h"
#include "M3DCOLOURSTATE.h"
#include "MECHLIST.h"
#include "BIT.h"
#include "SUSPENDDISTANCE.h"
#include "ZEROVECTOR.h"
#include "SVIDEOINFO.h"
#include "CSUPER.h"
#include "CCAMERA.h"
#include "CBIT.h"
#include "CNONRENDEREDBIT.h"
#include "CLIGHT.h"
#include "CPOWERUP.h"
#include "CCAR.h"
#include "TRICKOB.h"
#include "CPANELDATA.h"
#include "CBRUCE.h"
#include "TRIG.h"
#include "TRIGNODE.h"
#include "TRIGOBJECT.h"
#include "SFX.h"
#include "OB.h"
#include "MESS.h"
#include "UTILS.h"
#include "CAR.h"
#include "POWERUP.h"
#include "BACKGRND.h"
#include "PLATFORM.h"
#include "CPLATFORM.h"
#include "EXP.h"
#include "M3DINIT.h"
#include "REDBOOK.h"
#include "SPOOL.h"

#include "RESTARTNAMETABLES.h"
#include "MEM.h"
#include "FILEIO.h"
#include "CVECTOROPS.h"

#include "FRONT.h"
#include "FRONTSTATUS.h"
#include "CAREER.h"
#include "PHYSICS.h"
#include "SKATERANIMS.h"
#include "CCOMPETITION.h"
#include "COMPETITION.h"
#include "TAG.h"
#include "PLAYERS.h"
#include <STDIO.H>
#include <STRINGS.H>
#include "DBAPI.h"

/**
 * Gaps of the game's levels, with a heading before each group: what cancels the gap, the
 * goal it counts toward, its number, points and name. The last four digits of the number
 * tell the level: they lie between GapTypeStart and GapTypeEnd of its entry in Levels.
 */
SGapTrick GameGapTricks[] = {
    // Chopper Drop
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "AIR GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 1100, 100, "[70FT]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 1101, 200, "[80FT]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 1102, 300, "[90FT]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 1105, 500, "[INTO THE HELI]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "GRIND GAPS"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 1200, 500, "[HELI GRIND]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 1202, 100, "[1 POTATO]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 1203, 200, "[2 POTATO]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 1204, 400, "[3 POTATO]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "LIP GAPS"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 1300, 500, "[WHOOMAH]"},
    // Marseille
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "AIR GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3000, 250, "[OVER THE GATE]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3001, 500, "[OVER THE CROSSBAR]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3004, 1000, "[FREAKIN' HUGE HIP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3005, 200, "[DUMPSTER POP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3006, 250, "[TABLE POP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3007, 250, "[2 THE BOX]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3008, 250, "[OVER THE TABLE]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3011, 250, "[BOX 2 BOX ACTION]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3013, 1000, "[HUMPTEY HUMPS!!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3014, 150, "[SHORTY DUMPSTER POP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3015, 150, "[SHORTY TABLE POP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3018, 100, "[OVER THE LIL' 4]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3019, 250, "[UP THE LIL' 4]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3020, 500, "[BIG OL' STANKY GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3021, 250, "[WATER UP LE BACKSIDE]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3022, 1000, "[BIG MOUTH GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3023, 250, "[UP!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3024, 500, "[UP!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3025, 1000, "[AND AWAY!!!]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "GRIND GAPS"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3100, 250, "[RAIL 2 LEDGE]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3101, 250, "[LEDGE 2 RAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3102, 2000, "[LAMP STOMP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3104, 50, "[RAIL 2 RAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3105, 2000, "[KNUCKLIN' FUTS!!!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3107, 1000, "[DUMPSTER STOMP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3108, 1000, "[KINK CLANK]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3110, 1000, "[KINK STOMP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3111, 500, "[THE HIDDEN 4 KINK!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3112, 1500, "[CROSSBAR STOMP]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "MANUAL GAPS"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "LIP GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3200, 250, "[BOOMIN' EXTENSION]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3201, 250, "[STANKY EXTENSION]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3202, 250, "[U.U.A. EXTENSION]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "OTHER GAPS"},
    {SGapTrick::GAP_PUREWALLRIDE, SGapTrick::NoGoal, 3150, 500, "[WALL CRAWLER]"},
    // School II
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "AIR GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3300, 500, "[LEAP OF FAITH!!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3301, 750, "[CARLSBAD GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3302, 500, "[DROP OUT ROOF GAP!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3303, 750, "[CRAZY ROOF GAP!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::TrickGoal, 3304, 250, "[TC'S ROOF GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3305, 1000, "[SUICIDAL ROOF GAP!!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3306, 500, "[AWNING HOP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3307, 250, "[TABLE TRANSFER]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3310, 750, "[2 DA ROOF!!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3311, 750, "[HUGE TRANSFER!!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3312, 1000, "[MAD SKEELZ ROOF GAP!!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3313, 500, "[OVERHANG AIR]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3314, 1000, "[BALCONY 2 AWNING!!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3315, 2500, "[ARE YOU SERIOUS?!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3316, 250, "[OVER THE WALL...]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3317, 500, "[AND DOWN THE BANK!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3318, 500, "[CARLSBAD 11 SET]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3319, 500, "[3 POINTS!!!]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "GRIND GAPS"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::GapGoal, 3400, 250, "[ROLL CALL! GONZ RAIL!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3401, 500, "[BIG RANCHO BENCH GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3402, 250, "[GYM RAIL 2 RAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3403, 250, "[OVERHANG STOMP!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3404, 250, "[RACK 'EM UP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3405, 250, "[POLE STOMP!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3406, 500, "[POLE 2 BRIX!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3407, 500, "[BANK 2 LEDGE]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3408, 750, "[FLYIN' THE FLAG!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::GapGoal, 3409, 500, "[ROLL CALL! NIGHTMARE RAIL!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3410, 500, "[BENDY'S CURB]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3411, 750, "[STAGE RAIL 2 RAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::GapGoal, 3412, 250, "[ROLL CALL! OPUNSEZMEE RAIL!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3413, 750, "[KICKER 2 HOOK]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3414, 1000, "[BACKBOARD DANCE!]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "MANUAL GAPS"},
    {SGapTrick::GAP_MANUALEND, SGapTrick::NoGoal, 3500, 500, "[2 WHEELIN' TC'S ROOF]"},
    {SGapTrick::GAP_MANUALEND, SGapTrick::NoGoal, 3501, 500, "[LEDGE ON EDGE]"},
    {SGapTrick::GAP_MANUALEND, SGapTrick::NoGoal, 3502, 500, "[BENDY'S FLAT]"},
    {SGapTrick::GAP_MANUALEND, SGapTrick::NoGoal, 3503, 250, "[PLANTER ON EDGE]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "LIP GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3351, 500, "[ARCH EXTENSION]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3352, 1000, "[LIL' GUPPY EXTENSION!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3353, 2500, "[MID SQUID EXTENSION!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3354, 5000, "[HIGH DIVE EXTENSION!!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3355, 500, "[STARTING BLOCKS EXTENSION!!!]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "OTHER GAPS"},
    {SGapTrick::GAP_PUREWALLRIDE, SGapTrick::NoGoal, 3450, 500, "[ROCK THE BELLS!]"},
    // Venice Beach
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "AIR GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3600, 500, "[MUSKA'S GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3601, 200, "[TABLE POP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3602, 500, "[TIGHT LANDING TRANSFER]"},
    {SGapTrick::GAP_OLD, SGapTrick::GapGoal, 3603, 1000, "[VB! HUGE TRANSFER!!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3604, 250, "[CAKE TRANSFER]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3605, 250, "[WEST SIDE TRANSFER]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3608, 500, "[BIG DOUBLE 5 SET]"},
    {SGapTrick::GAP_OLD, SGapTrick::GapGoal, 3609, 500, "[VB! PIT TRANSFER]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3610, 1000, "[MASSIVE 20 SET!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3611, 250, "[WEE LIL' ROOF GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3612, 500, "[NICE MID SIZE ROOF GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3613, 1000, "[SIIIIICK ROOF GAP!!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3614, 200, "[SHORTY PLANTER POP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3615, 500, "[PLANTER POP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3616, 500, "[ROOF 2 RAMP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3617, 750, "[RAMP 2 ROOF]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3618, 1000, "[HUGE ROOF 2 RAMP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3619, 1500, "[HUGE RAMP 2 ROOF]"},
    {SGapTrick::GAP_OLD, SGapTrick::GapGoal, 3620, 100, "[VB SKINNY TRANSFER]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3621, 1000, "[FATTY TRANSFER]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3622, 100, "[UP!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3623, 250, "[UP!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3624, 500, "[AND AWAY!!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::GapGoal, 3625, 500, "[VB! LEDGE TRANSFER]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3626, 250, "[CANYON JUMP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3627, 750, "[UPHILL CANYON JUMP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3628, 500, "[LIL' VENT GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3629, 1000, "[BIG VENT GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3630, 750, "[VENT 2 ROOF GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 3631, 250, "[LEDGE 9 SET]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "GRIND GAPS"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3700, 500, "[BENCH TRIPPIN']"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3701, 500, "[LEDGE 2 LEDGE]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::TrickGoal, 3702, 250, "[THE VENICE LEDGE]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3703, 200, "[SEASIDE HANDRAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3704, 500, "[10 POINT LANDING!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3705, 2500, "['ROUND THE HORN!!!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 3706, 1000, "[THE HIGH WIRE]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "MANUAL GAPS"},
    {SGapTrick::GAP_PUREMANUAL, SGapTrick::NoGoal, 3800, 250, "[HE COULD GO...]"},
    {SGapTrick::GAP_PUREMANUAL, SGapTrick::NoGoal, 3801, 500, "[ALL THE WAY...]"},
    {SGapTrick::GAP_PUREMANUAL, SGapTrick::NoGoal, 3802, 1000, "[TOUCHDOWN!!!]"},
    {SGapTrick::GAP_PUREMANUAL, SGapTrick::NoGoal, 3804, 750, "[CANDY CANE MANUAL]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "LIP GAPS"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "OTHER GAPS"},
    // Skate Heaven
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "AIR GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4000, 250, "[DROPPING IN ON TONY]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4001, 1000, "[UP 2 COMBI]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4002, 50, "[DOWN 2 TONYS ISLAND]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4003, 800, "[GUTTER 2 SAN DIEGUITO ROOF]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4004, 1500, "[ZIG GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4005, 2000, "[ZAG GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4006, 800, "[WUSSY SNAKE GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4007, 2000, "[REVERSE ZIG GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4008, 2000, "[REVERSE ZAG GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4009, 1000, "[REVERSE WUSSY SNAKE GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4010, 300, "[ISLE OF TONY 2 SADLANDS]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4011, 800, "[SADLANDS PATH GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4012, 500, "[HOUSE OF TONY 2 SADLANDS]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4013, 50, "[SAN DIEGUITO HALL 2 SADLANDS]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4014, 500, "[SAN DIEGUITO WINDOW 2 SADLANDS]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4015, 1500, "[TIGHT LANDING]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4016, 100, "[SAN DIEGUITO TEN SET]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4017, 400, "[BIG FAT GRASSY GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4018, 50, "[GRASSY GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4019, 2000, "[FEED ME!!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4020, 800, "[NORTHWEST SNAKE GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4021, 800, "[NORTHEAST SNAKE GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4022, 1000, "[SOUTHERN SNAKE GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4023, 50, "[WEAK SAUCE ZIG GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4024, 50, "[WEAK SAUCE ZAG GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4025, 50, "[WEAK SAUCE WUSSY SNAKE GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4026, 300, "[PLATFORM GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4027, 300, "[AIRS HOLE]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4028, 1000, "[SADLANDS UP 2 ISLE OF TONY]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4029, 1000, "[OVER THE DOME]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4030, 1000, "[CLEARING THE SWINGS]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4031, 1000, "[JUMPIN DA HUB]"},
    {SGapTrick::GAP_GRIND_CANCELS, SGapTrick::NoGoal, 4032, 1000, "[TUNNEL OF LUVIN]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4035, 500, "[BLOWIN IT OUT THE HOLE!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4036, 4000, "[PIT O DOOM!!!]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4039, 500, "[SADLANDS 2 SAN DIEGUITO HALL]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4040, 500, "[THE HOLY CRAIL]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "GRIND GAPS"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24000, 2000, "[RADRAMP 2 SNAKERUN]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24001, 400, "[RADRAMP 2 ISLANDS EDGE]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24002, 600, "[GUTTER 2 SAN DIEGUITO ROOF]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24003, 1000, "[UP 2 PIPE RAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24004, 2000, "[LONGRAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24005, 50, "[RAIL 2 SNAKERUN]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24006, 300, "[RAMP 2 RAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24007, 300, "[90 DEGREE SADLANDS RAIL GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24008, 75, "[RAMP RAIL GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24009, 500, "[90 DEGREE RAMP RAIL GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24010, 500, "[FENCE 2 RADRAMP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24011, 2000, "[OFF THE ROOF 2 RAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24012, 4000, "[TIME 2 FEED THE VOLCANO!!!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24013, 600, "[ISLE OF TONY 2 EDGE]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24015, 500, "[SAN DIEGUITO HALL 2 EDGE]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24016, 1600, "[SAN DIEGUITO ROOF 2 EDGE]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24017, 2000, "[BENCH GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24022, 450, "[RIMRAIL GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24023, 2000, "[SWINGING THE SET]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24024, 5000, "[BENCH GAP SERIES]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24025, 900, "[SOUTHERN SWINGRAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24026, 900, "[NORTHERN SWINGRAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24027, 350, "[MID INTERSECT SAD GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24028, 200, "[SOUTHERN INTERSECT SAD GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24029, 200, "[NORTHERN INTERSECT SAD GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24030, 300, "[NORTHERN CROSSOVER SAD GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24031, 300, "[SOUTHERN CROSSOVER SAD GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24033, 700, "[TOP OF DA WORLD MA!!!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24034, 4000, "[KICKER 2 RAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24035, 1500, "[KICKER 2 RAILSPAN]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24036, 1500, "[RAIL 2 KICKER 2 RAIL 2 BENCH]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24037, 300, "[CHEN RAIL SERIES]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "MANUAL GAPS"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "LIP GAPS"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "OTHER GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4033, 2500, "[WOOHOOO OH HO YEEHEE!!!]"},
    {SGapTrick::GAP_GRIND_CANCELS | SGapTrick::GAP_AIR_CANCELS, SGapTrick::NoGoal, 4034, 5000, "[CLEANING THE PIPES]"},
    // The Bullring
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "AIR GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4500, 200, "[LAUNCHIN ON UP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4501, 300, "[LAUNCHIN THE PIPE]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4502, 1000, "[TIGHT GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4503, 100, "[PLAT GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4504, 50, "[WUSSY ROLLIN GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4505, 300, "[ROLLIN GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4506, 600, "[BIG ENCHILADA MAMA]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4507, 1500, "[JUMPIN DA HUMPS]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4509, 400, "[AIR TORO]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 4510, 150, "[GATE GAP]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "GRIND GAPS"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24500, 500, "[FRIGGIN A HOMBRE]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24501, 250, "[ENJOYIN THE VIEW]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24502, 450, "[GRINDIN THE PIPE]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24503, 1000, "[BOX TO BANANA]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24505, 400, "[KINK]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24506, 750, "[RAIL PLAT GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24507, 1, "[LIL WEE WUSSY GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24508, 500, "[RAMP RAIL TO BANANA]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24509, 1000, "[LAUNCH TO BANANA]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24510, 2000, "[LAUNCH TO RAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24511, 500, "[BOX TO RAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24512, 500, "[NICE FRIGGIN ANKLES]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24513, 500, "[NAILIN DA RAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24514, 650, "[TAKIN THE HIGH ROAD]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24515, 500, "[WAY TO GO AMIGO]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24516, 500, "[RAMP RAIL TO RAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24517, 1500, "[CLENCHFEST!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 24518, 1500, "[FINESSE TEST]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "MANUAL GAPS"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "LIP GAPS"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "OTHER GAPS"},
    {SGapTrick::GAP_OFFGROUND, SGapTrick::NoGoal, 14500, 2000, "[THREADIN THE NEEDLE]"},
    {SGapTrick::GAP_OFFGROUND, SGapTrick::NoGoal, 14501, 50, "[UP TO THE STANDS]"},
    {SGapTrick::GAP_GRIND_CANCELS | SGapTrick::GAP_AIR_CANCELS, SGapTrick::NoGoal, 4512, 5000, "[WAY TO GO GRINGO!!!]"},
    // SkateStreet
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "AIR GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2100, 100, "[HP TO BOWL]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2101, 100, "[BOWL TO HP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2102, 100, "[BULLET BOWL HOP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2103, 100, "[OVER THE DECK]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2104, 100, "[DAAAAAY TRIPPER]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2105, 100, "[GIMME GAP REDUX]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2106, 100, "[SODEE POP GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2108, 100, "[CUT THE CORNER]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2109, 100, "[HIGH STICKER]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2112, 50, "[RAILING HOP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2113, 50, "[OVER THE BRIDGE]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2114, 10, "[OVER THE WALL]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2115, 100, "[SHOOT THE GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2117, 150, "[NO KIDDING AROUND]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2118, 150, "[STAIRSET]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2119, 150, "[HEXBOX GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2127, 250, "[HIGH JUMPER]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "GRIND GAPS"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 2107, 100, "[VAN SECRET AREA KEY]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 2111, 50, "[RAIL SECRET AREA KEY]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22100, 100, "[NAIL THE RAIL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22101, 100, "[HP TO RAILBOX]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22102, 100, "[WAVE WALL MINIGAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22103, 100, "[SURFIN U.S.A.]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22104, 100, "[SKATIN ON THE DOCK OF THE BAY]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22105, 500, "[CIRCLE THE POOL]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22106, 100, "[HAVIN A PICNIC]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22107, 100, "[EXTENSION TRANSFER]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22108, 100, "[BIG AIR RAILING GRIND]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22109, 50, "[RAIL TO RAIL]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "MANUAL GAPS"},
    {SGapTrick::GAP_PUREMANUAL, SGapTrick::NoGoal, 2123, 100, "[FUNBOX WHEELIE]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "LIP GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2120, 100, "[BOWL LIP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2121, 100, "[HP LIP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2122, 100, "[RIDE THE WAVE]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2124, 100, "[GULLY LIP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2125, 100, "[BOWL ENVY]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2126, 100, "[MR. SMALL LIPS]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "OTHER GAPS"},
    // NY City
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "AIR GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 22401, 100, "[PIGEON PUDDIN' GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 22413, 100, "[RAMP TO PARK GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 22414, 250, "[RAMP TO STATUE SHORTY GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 22415, 250, "[POUNCER WAS HERE]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 22418, 100, "[AWNING AIR]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 22419, 50, "[KICK IT]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 22425, 150, "[TAKE IT TO THE BRIDGE]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 22427, 250, "[OVER THE ROAD]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 22429, 250, "[BIG AIR OUT OF THE BANKS]"},
    {SGapTrick::GAP_PURE, SGapTrick::NoGoal, 22431, 100, "[OVER THE BANKS BARRIER]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 22437, 500, "[PILLAR AIR]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 22439, 50, "[ROCK IT AIR]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "GRIND GAPS"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22400, 100, "[BENCH-HOPPIN]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22402, 100, "[LEFT SIDE PIT RAIL STOMP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22403, 100, "[BANKS SPANK]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22404, 100, "[PARKING METER GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22405, 100, "[YOU'RE NEXT IN LINE]"},
    {SGapTrick::GAP_OFFGROUND, SGapTrick::NoGoal, 22406, 100, "[THE EASY WAY]"},
    {SGapTrick::GAP_OFFGROUND, SGapTrick::NoGoal, 22407, 500, "[THE HARD WAY]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::TrickGoal, 22408, 100, "[JOEY'S SCULPTURE]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22409, 100, "[RIGHT SIDE PIT RAIL STOMP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22410, 100, "[JAMIE'S STEPS]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22411, 100, "[BANKS FENCE GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22412, 100, "[BANKS ROAD GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22416, 100, "[REBAR TO RAIL GAP]"},
    {SGapTrick::GAP_OFFGROUND, SGapTrick::GapGoal, 22421, 100, "[RIDE THE RAILS]"},
    {SGapTrick::GAP_OFFGROUND, SGapTrick::NoGoal, 22417, 100, "[ACROSS THE PIT]"},
    {SGapTrick::GAP_OFFGROUND, SGapTrick::NoGoal, 22420, 100, "[CORNER CUT]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22422, 500, "[PATH LESS TRAVELED]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22423, 100, "[PARK ENTRANCE GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22428, 1000, "[SIDEWALK BOMB]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22432, 1000, "[CHANGIN TRAINS]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22434, 100, "[GRAB A SNACK AND SIT DOWN.]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22435, 100, "[BUUURP!  NOW GO SKATE.]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22436, 50, "[RE-REBAR]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22440, 500, "[SLAM DUNK]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "MANUAL GAPS"},
    {SGapTrick::GAP_PUREMANUAL, SGapTrick::NoGoal, 22433, 250, "[THE BRIDGE]"},
    {SGapTrick::GAP_PUREMANUAL, SGapTrick::NoGoal, 22438, 250, "[GOING DOWN?]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "LIP GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 22424, 100, "[PHAT LIP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 22426, 100, "[WAAAAY UP THERE]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "OTHER GAPS"},
    {SGapTrick::GAP_PUREWALLRIDE, SGapTrick::NoGoal, 22430, 100, "[BANKS BARRIER WALLRIDE]"},
    // Philadelphia
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "AIR GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2500, 500, "[THPS FOUNTAIN GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2501, 500, "[CHILLIN' ON THE BALCONY]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2502, 100, "[STAIR SET]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2503, 100, "[UP THE SMALL STEP SET]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2504, 100, "[BENCH GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2505, 250, "[PHILLYSIDE HP TRANSFER]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2510, 100, "[WORLDS MOST OBVIOUS GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2511, 100, "[PHILLYSIDE HOP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2512, 50, "[POST OLLIE]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2513, 10, "[EASY POST OLLIE]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2514, 50, "[STATUE HOP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2515, 250, "[PILLAR FIGHT]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "GRIND GAPS"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22502, 250, "[TELEPHONE CO. GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22503, 750, "[WORLDS SECOND MOST OBVIOUS GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 22504, 1500, "[GRIND OF FAITH]"},
    {SGapTrick::GAP_OFFGROUND, SGapTrick::NoGoal, 12500, 500, "[GRIND UP DEM STAIRS]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::TrickGoal, 12502, 500, "[AWNING GRIND]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12503, 500, "[LITTLE CORNER GRIND]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12504, 500, "[FLY BY WIRE]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12506, 500, "[DEATH FROM ABOVE]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12507, 50, "[TRACK SMACK]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12508, 100, "[HOBO GRIND]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12510, 100, "[PLANTER TRANSFER]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12511, 100, "[RAILING TO PLANTER]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12514, 500, "[TRAIN HARD]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12515, 150, "[PILLAR HOP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12516, 250, "[FUNBOX TRANSFER]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12517, 150, "[PLANTER DOUBLE PILLAR GAP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12518, 150, "[JUST VISITING]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12519, 750, "[FOUNTAIN PING!]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12520, 150, "[SHORT STAIR]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12521, 250, "[MEDIUM STAIR]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 12522, 500, "[LONG STAIR]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "MANUAL GAPS"},
    {SGapTrick::GAP_PUREMANUAL, SGapTrick::NoGoal, 12505, 100, "[FUNBOX WHEELIE]"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, 12509, 500, "[FLATLANDS TECHIN']"},
    {SGapTrick::GAP_GROUND_CANCELS, SGapTrick::NoGoal, 12512, 2500, "[ROCKIN' THE STAIRS]"},
    {SGapTrick::GAP_PUREMANUAL, SGapTrick::NoGoal, 12513, 500, "[MANUAL STIMULATION]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "LIP GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::GapGoal, 22512, 100, "[PHILLYSIDE NEW BOWL LIP]"},
    {SGapTrick::GAP_OLD, SGapTrick::GapGoal, 22513, 100, "[PHILLYSIDE HP LIP]"},
    {SGapTrick::GAP_OLD, SGapTrick::GapGoal, 22514, 100, "[PHILLYSIDE BIG BOWL LIP]"},
    {SGapTrick::GAP_OLD, SGapTrick::GapGoal, 22515, 100, "[PHILLYSIDE MID BOWL LIP]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "OTHER GAPS"},
    // The Hangar
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "AIR GAPS"},
    {SGapTrick::GAP_PURE, SGapTrick::GapGoal, 2701, 500, "[HALFPIPE HANGTIME]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::TrickGoal, 2702, 250, "[HALFPIPE GRIND]"},
    {SGapTrick::GAP_OFFGROUND, SGapTrick::NoGoal, 2703, 100, "[ROLLIN GAP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2706, 100, "[CHOPPER HOP]"},
    {SGapTrick::GAP_OLD, SGapTrick::GapGoal, 2709, 500, "[WINGTIP HANGTIME]"},
    {SGapTrick::GAP_OLD, SGapTrick::GapGoal, 2710, 500, "[SKYCRANE HANGTIME]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2712, 250, "[FLYIN HIGH]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2713, 500, "[AIR OVER THE DOOR]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2721, 250, "[ITS COLD UP HERE]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "GRIND GAPS"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 2704, 250, "[LIL LIGHT HOPPER]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 2705, 500, "[BIG LIGHT HOPPER]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 2707, 100, "[RAIL-GUIDED MISSILE]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 2708, 100, "[RAILDROP]"},
    {SGapTrick::GAP_OLD_RAILEND, SGapTrick::NoGoal, 2714, 500, "[LIGHT CORNER]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "MANUAL GAPS"},
    {SGapTrick::GAP_MANUALEND, SGapTrick::NoGoal, 2700, 500, "[INSTRUMENT LANDING]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "LIP GAPS"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2711, 100, "[HIGH STEPPIN']"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2716, 100, "[ONE HALF PIPE LIP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2717, 100, "[THE OTHER HALF PIPE LIP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2718, 100, "[WIND TUNNEL BACK WALL]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2719, 100, "[UPWIND LIP]"},
    {SGapTrick::GAP_OLD, SGapTrick::NoGoal, 2720, 100, "[DOWNWIND LIP]"},
    {SGapTrick::GAP_HEADING, SGapTrick::NoGoal, SGapTrick::HeadingType, 0, "OTHER GAPS"},
    {0, SGapTrick::NoGoal, SGapTrick::EndOfGaps, 0, 0},
};

/** Restarts that a level can have. */
enum { MaxTrigMenuEntries = 40 };

/** Names of the restarts for the cheat menu, for a game of Horse, and all of them. */
char *CheatRestarts[MaxCheatRestarts + 1] = {0};
char *HorseRestarts[MAX_HORSE_RESTARTS] = {0};
char *MenuFilenamePointers[MaxTrigMenuEntries] = {0};

Sint32 NumCheatRestarts = 0;
Sint32 NumHorseRestarts = 0;
Uint16 *TrigFile = 0;
Sint32 RestartNode = NO_NODE;
Sint16 **OffsetList = 0;
Sint32 NumNodes = 0;
char *pCurrentObjFile = 0;
Sint32 NumTrigMenuEntries = 0;
SCommandPoint *CommandPoints = 0;
Sint32 TotalCommandPointMemory = 0;

enum { CommandPointBucketCount = 256, CommandPointBucketMask = CommandPointBucketCount - 1 };
/** Command points by the low byte of their checksum. */
static SCommandPoint *HashTable[CommandPointBucketCount];

/** Trigger commands besides those in TRIG.h that this file gives an effect or a length of their own. */
enum {
    SETCHEATRESTARTS = 2,
    SENDPULSE = 3,
    SENDACTIVATE = 4,
    SENDSUSPEND = 5,
    SENDSIGNAL = 0x0A,
    SENDKILL = 0x0B,
    SENDKILLLOUDLY = 0x0C,
    SENDVISIBLE = 0x0D,
    SETFOGGINGPARAMS = 0x68,
    PLAYSOUND = 0x69,
    STOPSOUND = 0x6A,
    SPOOLIN = 0x7E,
    SPOOLOUT = 0x7F,
    SPOOLENV = 0x80,
    SPOOLLOCK = 0x81,
    SETCAMANGLE = 0x82,
    BACKGROUNDON = 0x83,
    BACKGROUNDOFF = 0x84,
    KILLEVERYTHINGINBOX = 0x85,
    SETINITIALPULSES = 0x86,
    SETCAMDISTXZ = 0x87,
    ALLOWXA = 0x88,
    DISALLOWXA = 0x89,
    SETRESTART = 0x8C,
    SETVISIBILITYINBOX = 0x8D,
    SETOBJFILE = 0x8E,
    SETCAMDISTY = 0x8F,
    SETCAMOFFSETX = 0x90,
    SETCAMOFFSETY = 0x91,
    SETCAMOFFSETZ = 0x92,
    SETGAMELEVEL = 0x93,
    IFPULSECOUNT = 0x94,
    MIDICHANNELMUTE = 0x96,
    SETDUALBUFFERSIZE = 0x97,
    SETCAMCOLIJSIDE = 0x99,
    SETCAMCOLIJBACK = 0x9A,
    MIDIFADEIN = 0x9B,
    MIDIFADEOUT = 0x9C,
    SETREVERBTYPE = 0x9D,
    ENDLEVEL = 0x9E,
    SPOOLMIDI = 0x9F,
    SETCAMMODE = 0xA0,
    SETCAMCOMPLEXMODE = 0xA1,
    IGNOREBRUCEINPUT = 0xA3,
    SETCAMCOLIJANGLESIDE = 0xA4,
    SETCAMCOLIJANGLEBACK = 0xA5,
    SETOTPUSHBACK = 0xA6,
    SETCAMZOOM = 0xA7,
    SETCAMPITCHDAMP = 0xA8,
    SETOTPUSHBACK2 = 0xA9,
    SETSUSPENDDISTANCE = 0xAA,
    BACKGROUNDCREATE = 0xAB,
    SETCAMYDAMP = 0xAC,
    SETCAMFOCUSEQUALSTRIPOD = 0xAD,
    SETRESTARTNOMESSAGE = 0xB0,
    IGNOREBRUCEINPUTFREEZE = 0xB1,
    SETRESTART2 = 0xB2,
    SETFADECOLOR = 0xC8
};

/** Flags in the list of an object node. */
enum { CREATEDATSTART = 1, ACTIVEWHENCREATED = 2, MANUALSUSPENDCONTROL = 4 };

/** First word after the position of a power-up node that is made with the level. */
enum { PowerUpAtStart = 1 };

/** Halfword of a node that holds the number of its links; most nodes have it right after their type. */
enum { NodeLinks = 1, PowerUpNodeLinks = 2, ObjectNodeLinks = 3 };

/** The file starts with three words, the last of them the number of nodes; their offsets follow. */
enum { TrigFileNodeCount = 4, TrigFileHeaderWords = 3 };

/** How linked objects are killed: they die at once, or are hit with all of their health. */
enum { QUIETLY = 0, LOUDLY = 1 };

/** What SETVISIBILITYINBOX does with the items, for the current player's view or for both. */
enum { HideForPlayer = 0, ShowForPlayer = 1, HideForAll = 2, ShowForAll = 3 };

static void ExecuteCommandList(Uint16 *pCommands, Sint32 Node, Sint32 WaitForSpooling);

/**
 * Empty the list of the level's restarts. Nothing shows this list; the cheat
 * menu has its own.
 */
void Trig_ClearTrigMenu(void)
{
    for (Sint32 i = 0; i < MaxTrigMenuEntries; i++)
        MenuFilenamePointers[i] = 0;
    NumTrigMenuEntries = 0;
}

/**
 * Allocate a command point and push it onto both the CommandPoints list and
 * the HashTable bucket chosen by the low byte of its checksum. Collision,
 * executed and pulse state all start cleared.
 *
 * @param checksum  Checksum of the environment model whose collision fires the point.
 * @param node  Index of the trigger node that owns the point.
 * @param pCommands  Command list run when the point fires.
 */
static void CreateCommandPoint(Uint32 checksum, Uint16 node, Uint16 *pCommands)
{
    SCommandPoint *pNewCommandPoint = (SCommandPoint *)Mem_New(sizeof(SCommandPoint), SMALLHEAP, 1);

    pNewCommandPoint->pNext = CommandPoints;
    CommandPoints = pNewCommandPoint;
    TotalCommandPointMemory += sizeof(SCommandPoint) + MemAllocationOverhead;
    pNewCommandPoint->pNextSimilar = HashTable[checksum & CommandPointBucketMask];
    HashTable[checksum & CommandPointBucketMask] = pNewCommandPoint;
    pNewCommandPoint->Collision = 0;
    pNewCommandPoint->Executed = 0;
    pNewCommandPoint->NodeIndex = node;
    pNewCommandPoint->pCommands = pCommands;
    pNewCommandPoint->Checksum = checksum;
    pNewCommandPoint->PulsesReceived = 0;
    pNewCommandPoint->NumPulsesSet = 0;
    pNewCommandPoint->NumPulses = 0;
}

/**
 * Empty the command-point hash table and free every command point,
 * subtracting each one from TotalCommandPointMemory.
 */
void Trig_DeleteCommandPoints(void)
{
    for (Sint32 i = 0; i < CommandPointBucketCount; i++)
        HashTable[i] = 0;

    SCommandPoint *pCP = CommandPoints;
    while (pCP != 0)
    {
        SCommandPoint *pNext = pCP->pNext;
        Mem_Delete(pCP);
        TotalCommandPointMemory -= sizeof(SCommandPoint) + MemAllocationOverhead;
        pCP = pNext;
    }
    CommandPoints = 0;
}

/**
 * Find the command point made from a trigger node.
 *
 * @param Node  Index of the trigger node in OffsetList, or NO_NODE.
 * @return The command point, or null when the node is of another type or has none.
 */
static SCommandPoint *GetCommandPoint(Sint32 Node)
{
    if (Node != NO_NODE)
    {
        if (*OffsetList[Node] == COMMANDPOINT)
        {
            for (SCommandPoint *pCP = CommandPoints; pCP != 0; pCP = pCP->pNext)
            {
                if (pCP->NodeIndex == Node) return pCP;
            }
        }
    }
    return 0;
}

/**
 * Clear selected collision bits on all command points.
 *
 * @param Player  Player-bit mask to clear.
 */
void Trig_ResetCPCollisionFlags(Sint32 Player)
{
    for (SCommandPoint *pCP = CommandPoints; pCP != 0; pCP = pCP->pNext)
        pCP->Collision &= ~Player;
}

/**
 * Clear executed bits once a player leaves a command point.
 *
 * @param Player  Player-bit mask whose completed state may be cleared.
 */
void Trig_ResetCPExecutedFlags(Sint32 Player)
{
    SCommandPoint *pCP = CommandPoints;
    while (pCP != 0)
    {
        if ((pCP->Executed & Player) && !(pCP->Collision & Player)) pCP->Executed &= ~Player;
        pCP = pCP->pNext;
    }
}

/**
 * Fire the command point for an environment model the current player has
 * collided with. Walks the checksum's hash chain marking each point with a
 * matching checksum as touched by the current player until it reaches one that
 * player has not executed; that point runs its command list, is marked
 * executed and is returned.
 *
 * @param checksum  Checksum of the collided environment model.
 * @param assert  Asks for a complaint about a checksum without a command point; not read.
 * @return Triggered command point, or null when no eligible point is found.
 */
SCommandPoint *Trig_TriggerCommandPoint(Uint32 checksum, bool assert)
{
    SCommandPoint *pSearch = HashTable[checksum & CommandPointBucketMask];
    while (pSearch != 0)
    {
        if (pSearch->Checksum == checksum)
        {
            Sint32 Player = pCurrentPlayer->mIndex + 1;
            pSearch->Collision |= Player;
            if ((pSearch->Executed & Player) == 0)
            {
                ExecuteCommandList(pSearch->pCommands, pSearch->NodeIndex, 0);
                pSearch->Executed |= Player;
                return pSearch;
            }
        }
        pSearch = pSearch->pNextSimilar;
    }
    return 0;
}

/**
 * Set RestartNode to the first restart node whose name matches, ignoring
 * case, or to NO_NODE when none does.
 *
 * @param pName  Name of the restart point.
 */
void Trig_SetRestart(char *pName)
{
    RestartNode = NO_NODE;
    for (Sint32 i = 0; i < NumNodes; i++)
    {
        Sint16 *pNode = OffsetList[i];
        if (*pNode == RESTART)
        {
            CVector Dummy;
            if (Utils_CompareStrings((char *)Trig_GetPosition(Dummy, i) + sizeof(CSVector), pName, CompareWholeString))
            {
                RestartNode = i;
                return;
            }
        }
    }
}

/**
 * Turn a skater half a turn, level it, and rebuild its rotation matrix, front
 * and up vectors from the new heading.
 *
 * @param pBruce  Skater to turn.
 */
void FudgeAngles(CBruce *pBruce)
{
    CVector Temp1;
    CVector Temp2;
    pBruce->mAngles.vz = 0;
    pBruce->mAngles.vx = 0;
    pBruce->mAngles.vy = (pBruce->mAngles.vy + HalfTurn) & AngleMask;
    Temp1.vx = -ONE;
    Temp1.vy = 0;
    Temp1.vz = 0;
    Utils_RotateY(Temp2, Temp1, pBruce->mAngles.vy);
    pBruce->mRight.vx = pBruce->mRotationMatrix.m[0][0] = Temp2.vx;
    pBruce->mRight.vy = pBruce->mRotationMatrix.m[1][0] = Temp2.vy;
    pBruce->mRight.vz = pBruce->mRotationMatrix.m[2][0] = Temp2.vz;
    Temp1.vx = 0;
    Temp1.vy = 0;
    Temp1.vz = -ONE;
    Utils_RotateY(Temp2, Temp1, pBruce->mAngles.vy);
    pBruce->mFront.vx = pBruce->mRotationMatrix.m[0][2] = Temp2.vx;
    pBruce->mFront.vy = pBruce->mRotationMatrix.m[1][2] = Temp2.vy;
    pBruce->mFront.vz = pBruce->mRotationMatrix.m[2][2] = Temp2.vz;
    pBruce->mUp.vx = pBruce->mRotationMatrix.m[0][1] = 0;
    pBruce->mUp.vy = pBruce->mRotationMatrix.m[1][1] = -ONE;
    pBruce->mUp.vz = pBruce->mRotationMatrix.m[2][1] = 0;
}

/**
 * Move every skater to the selected restart node and run its command list. In
 * a two-player game other than Horse the first skater is then moved 100 units
 * forward, or to the restart named "RE_2P" when the level has one.
 */
void Trig_ExecuteRestart(void)
{
    CVector StartPos;
    CSVector *pAngles = (CSVector *)Trig_GetPosition(StartPos, RestartNode);
    CBody *MechListCopy = MechList;
    while (MechListCopy != 0)
    {
        MechListCopy->mPos = StartPos;
        MechListCopy->mOldPos = StartPos;
        MechListCopy->mAngles = *pAngles;
        FudgeAngles((CBruce *)MechListCopy);
        MechListCopy->mShadowPos = MechListCopy->mPos;
        MechListCopy->mShadowPos.vy += 30 * ONE;
        MechListCopy = (CBody *)MechListCopy->mNextItem;
    }

    // The commands follow the name, at the next whole halfword.
    char *pName = (char *)(pAngles + 1);
    CBruce *pMan;
    while (*pName != 0)
    {
        pName++;
    }
    pName++;
    pName += (Sint32)pName & 1;
    ExecuteCommandList((Uint16 *)pName, RestartNode, 1);

    if (GNumberOfPlayers == 2 && GGame != GAME_HORSE)
    {
        // The two skaters must not start in the same place.
        pMan = SKATER_FIRST;
        pMan->mPos += pMan->mFront * 100;

        for (Sint32 i = 0; i < NumNodes; i++)
        {
            Sint16 *pNode = OffsetList[i];
            if (*pNode == RESTART)
            {
                CVector Dummy;
                if (Utils_CompareStrings((char *)Trig_GetPosition(Dummy, i) + sizeof(CSVector), "RE_2P", CompareWholeString))
                {
                    CVector StartPos;
                    pAngles = (CSVector *)Trig_GetPosition(StartPos, i);
                    pMan->mPos = StartPos;
                    pMan->mOldPos = StartPos;
                    pMan->mAngles = *pAngles;
                    FudgeAngles(pMan);
                }
            }
        }
    }
}

/**
 * Free the loaded trigger file and forget the cheat and horse restart names
 * that pointed into it.
 */
void Trig_DeleteTrigFile(void)
{
    if (TrigFile != 0)
    {
        Mem_Delete(TrigFile);
        TrigFile = 0;
    }
    NumCheatRestarts = 0;
    NumHorseRestarts = 0;
}

/**
 * Load `<Name>.trg` into a new TrigFile allocation and point OffsetList and
 * NumNodes at its node table (the count at byte 8, the offsets from byte 12),
 * turning each node offset into an address. When the last node is a TERMINATOR
 * the allocation is shrunk to end just past it, and the kept size is stored in
 * TrigFileSize.
 *
 * @param Name  Base filename loaded with the `.trg` extension.
 */
void Trig_LoadTRG(char *Name)
{
    TrigName = Name;
    char Buf[30];
    char *p = ".trg";
    char *pFrom = Name;
    char *pTo = Buf;

    while (*pFrom)
        *pTo++ = *pFrom++;
    while (*p)
        *pTo++ = *p++;
    *pTo = 0;

    TrigFile = (Uint16 *)Mem_New(FileIO_Open(Buf), SMALLHEAP, 1);
    FileIO_Load(TrigFile);
    FileIO_Sync();

    // Offsets in the file become addresses.
    Uint32 *pTRG = (Uint32 *)TrigFile;
    NumNodes = TrigFile[TrigFileNodeCount];
    pTRG += TrigFileHeaderWords;
    OffsetList = (Sint16 **)pTRG;
    for (Sint32 i = 0; i < NumNodes; i++)
        *pTRG++ += (Uint32)TrigFile;

    if (*OffsetList[NumNodes - 1] == TERMINATOR)
    {
        char *pStart = (char *)TrigFile;
        Sint32 newsize = (char *)OffsetList[NumNodes - 1] - pStart;
        newsize = (newsize + sizeof(Sint16) + 3) & ~3;
        Mem_Shrink(pStart, newsize);
        TrigFileSize = newsize;
    }
}

/** Buffer that a trigger command asks for; nothing ever allocates it. */
static Uint32 *pPSXDualBuffer = 0;

Sint32 TrigFileSize;
char *TrigName;

/**
 * Search a trigger node's flag list, up to its TrigFlagsEnd, for a flag
 * identifier.
 *
 * @param flag Flag identifier to search for.
 * @param pFlags First byte of the flag list.
 * @return 1 when the identifier is present; otherwise 0.
 */
Uint8 GetFlag(Uint8 flag, Uint8 *pFlags)
{
    while (*pFlags != TrigFlagsEnd)
    {
        if (*pFlags == flag)
        {
            return 1;
        }
        pFlags++;
    }
    return 0;
}

/**
 * Step past a trigger node's flag list.
 *
 * @param pFlags First byte of the flag list.
 * @return First byte following the TrigFlagsEnd of the list.
 */
char *SkipFlags(Uint8 *pFlags)
{
    while (*pFlags != TrigFlagsEnd)
        pFlags++;
    return (char *)(pFlags + 1);
}

/**
 * Move a pointer from the type of a node past its links to the checksum of its
 * item, which starts at the next word boundary.
 */
#define SKIP_TO_CHECKSUM(pNode) \
    pNode++;                    \
    pNode += *pNode + 1;        \
    if ((Sint32)pNode & 2) pNode++

/**
 * Create a scripted actor, platform, traffic car or power-up from a node.
 * A seedable node uses the ordinary object layout and sets the seedable bit.
 * Objects start suspended unless marked active. A node can also disable
 * distance-based suspension and let its script control the body.
 *
 * @param NodeIndex  Index of the trigger node to build from.
 * @return Newly created body, or null for unsupported or failed creation.
 */
CBody *Trig_CreateObject(Sint32 NodeIndex)
{
    Sint32 Type;
    Sint32 NotSuspendedAtStart;
    Sint32 ManualSuspendControl = 0;
    Sint32 Seedable = 0;
    CBody *NewObject = 0;
    Sint16 *pInfo = OffsetList[NodeIndex];
    Sint32 NodeType = *pInfo++;
    CVector Pos;
    Uint16 *pStuff;
    Sint32 LifeTime;

    switch (NodeType)
    {
    case SEEDABLEBADDY:
        Seedable = 1;
        // Fall through. The two object nodes have the same layout.
    case BADDY:
    {
        Type = *pInfo;
        pInfo += 2;
        pInfo += *pInfo + 1; // Past the link count and links.
        NotSuspendedAtStart = GetFlag(ACTIVEWHENCREATED, (Uint8 *)pInfo);
        ManualSuspendControl = GetFlag(MANUALSUSPENDCONTROL, (Uint8 *)pInfo);

        pInfo = WHOLE_WORDS(Sint16, SkipFlags((Uint8 *)pInfo));

        switch (Type)
        {
        case SCRIPTONLYBADDY: NewObject = new CScriptOnlyBaddy(pInfo, NodeIndex); break;
        case PLATFORM: NewObject = new CPlatform(pInfo, NodeIndex); break;
        case CAR_TAXI:
        case CAR_POLICE:
        case CAR_BUS:
        case CAR_CABLE:
        case CAR_KART:
        case CAR_MAR:
        case CAR_BUL:
        case CAR_GULL: NewObject = new CCar(pInfo, NodeIndex, Type); break;
        }
        break;
    }
    case POWRUP:
    {
        Type = *pInfo & 0xFF;
        pStuff = Trig_GetPosition(Pos, NodeIndex);
        pStuff++;
        Uint16 flags = *pStuff++ == 0 ? PFLAG_DROPONCREATION : 0;
        LifeTime = *pStuff;
        // The 30 frame cheat leaves no power-ups in the level.
        if (Cheat_30 == 0)
        {
            NewObject = PowerUp_Create(Type, Pos, flags, LifeTime, NodeIndex);
            if (*Trig_GetLinksPointer(NodeIndex) != 0) ((CPowerUp *)NewObject)->SetNode(NodeIndex);
            NotSuspendedAtStart = 1;
        }
        break;
    }
    }

    if (NewObject != 0)
    {
        NewObject->mNode = NodeIndex;
        if (ManualSuspendControl != 0)
        {
            NewObject->mCBodyFlags &= ~CBody::CBODY_RADIALSUSPENSION;
        }
        if (Seedable != 0)
        {
            NewObject->mCBodyFlags |= CBody::CBODY_CANBESEEDED;
        }
        if (NotSuspendedAtStart == 0)
        {
            // Suspend the body through the list it was added to.
            CBody **ppList = 0;
            if (NewObject == BaddyList) ppList = &BaddyList;
            if (NewObject == EnvironmentalObjectList) ppList = &EnvironmentalObjectList;
            if (NewObject == PowerUpList) ppList = &PowerUpList;
            NewObject->Suspend(ppList);
        }
        return NewObject;
    }
    return 0;
}

/**
 * Deliver a trigger pulse to one node. Object and power-up nodes create their
 * object, command points count the pulse and run their command list,
 * triggered lights are created, trick objects are darkened, and rails are
 * switched on; other nodes ignore it.
 *
 * @param NodeIndex  Index of the trigger node receiving the pulse.
 */
void Trig_SendPulseToNode(Sint32 NodeIndex)
{
    Sint16 *pNode = OffsetList[NodeIndex];
    CVector Pos;

    switch (*pNode)
    {
    case BADDY:
    case POWRUP:
    case SEEDABLEBADDY: Trig_CreateObject(NodeIndex); break;
    case COMMANDPOINT:
    {
        SCommandPoint *pCommandPoint = GetCommandPoint(NodeIndex);
        pCommandPoint->PulsesReceived++;
        ExecuteCommandList(pCommandPoint->pCommands, NodeIndex, 0);
        break;
    }
    case OFFLIGHT:
    {
        // Clip distance, inner and fringe radii, amplitude, then the two colors.
        Uint16 *pStuff = Trig_GetPosition(Pos, NodeIndex);
        UseCacheForBits = 0;
        new CLight(Pos, NodeIndex, pStuff[0], pStuff[1], pStuff[2], pStuff[3], pStuff[4], pStuff[5], pStuff[6], pStuff[7], pStuff[8], pStuff[9]);
        UseCacheForBits = 1;
        break;
    }
    case RAILPOINT:
    case RAILDEF: Rail_SwitchOn(NodeIndex); break;
    case TRICKOB:
    case GOALOB: TrickOb_Pulsed(NodeIndex); break;
    }
}

/**
 * Send a pulse to each trigger node in a link list.
 *
 * @param pLinkInfo  Link list: a count followed by that many node indices.
 */
void Trig_SendPulse(Uint16 *pLinkInfo)
{
    Uint16 *pLink = pLinkInfo + 1;
    Uint16 NumLinks = *pLinkInfo;
    for (Sint32 i = 0; i < NumLinks; i++, pLink++)
        Trig_SendPulseToNode(*pLink);
}

/**
 * Kill every body of a list that was made from a trigger node.
 *
 * @param Node  Index of the trigger node whose bodies are killed.
 * @param pList  First body in the list.
 * @param How  QUIETLY, or LOUDLY to hit them with all of their health.
 */
static void KillInList(Sint32 Node, CBody *pList, Sint32 How)
{
    for (; pList != 0; pList = (CBody *)pList->mNextItem)
    {
        if (pList->mNode == Node)
        {
            switch (How)
            {
            case QUIETLY: pList->Die(); break;
            case LOUDLY: pList->Hit(pList->mHealth, ZeroVector, 0); break;
            }
        }
    }
}

/**
 * Show or hide every object linked from a trigger node. Linked power-ups and
 * environment items have the bits that hide them in a view cleared or set; in
 * a two-player game with a current player only the bit for that player's view
 * changes. Linked lights would be switched on when shown and, in a one-player
 * game, off when hidden, but are never found.
 *
 * @param node  Index of the trigger node whose links are affected.
 * @param visible  Nonzero to show linked objects; zero to hide them.
 */
static void SendVisibleFromNode(Sint32 node, Sint32 visible)
{
    Sint32 SetFlags;
    Sint32 ClearFlags;
    Uint16 *pNodes;
    Uint16 NumLinks;

    // In a two-player game the current player's own view is the one that changes.
    if (pCurrentPlayer == 0 || GNumberOfPlayers == 1)
    {
        SetFlags = ITEMFLAGS_INACTIVEINBOTH;
    }
    else
    {
        SetFlags = ITEMFLAGS_INACTIVE;
        if (pCurrentPlayer == MechList) SetFlags = ITEMFLAGS_INACTIVE2;
    }
    if (visible != 0)
    {
        ClearFlags = ~SetFlags;
        SetFlags = 0;
    }
    else
    {
        ClearFlags = -1;
    }

    pNodes = Trig_GetLinksPointer(node);
    NumLinks = *pNodes++;

    for (Sint32 i = 0; i < NumLinks; i++)
    {
        Uint16 VisNode = *pNodes++;
        Sint16 *pVisNode = OffsetList[VisNode];

        // Only the low byte of the type is looked at, so the case for lights is
        // never reached.
        switch (*pVisNode & 0xFF)
        {
            CPowerUp *pUp;
            CBit *pBit;

        case POWRUP:
            for (pUp = (CPowerUp *)PowerUpList; pUp != 0; pUp = (CPowerUp *)pUp->mNextItem)
            {
                if (pUp->mNode == VisNode)
                {
                    pUp->mFlags = (pUp->mFlags & ClearFlags) | SetFlags;
                    break;
                }
            }
            break;

        case OFFLIGHT:
            pBit = NonRenderedBitList;
            while (pBit != 0)
            {
                if (pBit->mType == BITTYPE_LIGHT)
                {
                    CLight *pLight = (CLight *)pBit;
                    if (pLight->mLifetime == VisNode)
                    {
                        if (visible != 0)
                        {
                            pLight->SwitchOn();
                        }
                        else
                        {
                            if (GNumberOfPlayers == 1) pLight->SwitchOff();
                        }
                        break;
                    }
                }
                pBit = pBit->mNext;
            }
            break;

        case CRATE:
        case BARREL:
        case GOALOB:
        case TRICKOB:
        {
            SKIP_TO_CHECKSUM(pVisNode);
            Item *pItem = Spool_FindEnviroItem(*(Uint32 *)pVisNode);
            if (pItem != 0) pItem->Flags = (pItem->Flags & ClearFlags) | SetFlags;
            break;
        }
        }
    }
}

/**
 * Kill every object linked from a trigger node. Platforms of an object node
 * that can be knocked over are left out of line collisions and, unless they are
 * bouncing already, send their death pulse and bounce off the current player;
 * if none bounced, the node's bodies in the baddy and environmental-object lists
 * are killed with KillInList. Linked environment items are hit or hidden in both
 * views, rails are removed, and lights die.
 *
 * @param Node  Index of the trigger node whose links are killed.
 * @param How  QUIETLY or LOUDLY.
 */
static void SendKillFromNode(Sint32 Node, Sint32 How)
{
    Uint16 *pNodes = Trig_GetLinksPointer(Node);
    Uint16 NumLinks = *pNodes++;
    Sint32 Bounced;

    for (Sint32 i = 0; i < NumLinks; i++)
    {
        Uint16 KillNode = *pNodes++;
        Sint16 *pKillNode = OffsetList[KillNode];
        CBody *pList;
        Bounced = 0;

        switch (*pKillNode)
        {
        case BADDY:
            // A platform that can be knocked over is bounced instead of
            // killed, and sends its pulse the first time.
            pList = EnvironmentalObjectList;
            while (pList != 0)
            {
                if (pList->mNode == KillNode)
                {
                    if (pList->mFlags & ITEMFLAGS_ISPLATFORM)
                    {
                        CPlatform *pPlatform = (CPlatform *)pList;
                        if (pPlatform->mSpecificFlags & PLATFORM_FLAG_IS_BOUNCY)
                        {
                            pPlatform->mFlags |= ITEMFLAGS_NONCOLLIDABLE;
                            if (!(pPlatform->mSpecificFlags & PLATFORM_FLAG_IS_BOUNCING))
                            {
                                Trig_SendPulse(Trig_GetLinksPointer(pPlatform->mNode));
                                pPlatform->mDeathPulseSent = 1;
                                pPlatform->Bounce(pCurrentPlayer, pCurrentPlayer->mVel);
                                Bounced = 1;
                            }
                        }
                    }
                }
                pList = (CBody *)pList->mNextItem;
            }
            if (!Bounced)
            {
                KillInList(KillNode, BaddyList, How);
                KillInList(KillNode, EnvironmentalObjectList, How);
            }
            break;

        case CRATE:
        case BARREL:
        {
            SKIP_TO_CHECKSUM(pKillNode);
            Item *pItem = Spool_FindEnviroItem(*(Uint32 *)pKillNode);
            if (pItem != 0)
            {
                if (How == LOUDLY)
                    Exp_HitEnvItem(pItem, 0, ExpForceDamage);
                else
                    pItem->Flags |= ITEMFLAGS_INACTIVEINBOTH;
            }
            break;
        }

        case LIGHT:
        case OFFLIGHT:
            for (CBit *pBit = NonRenderedBitList; pBit != 0; pBit = pBit->mNext)
            {
                if (pBit->mType == BITTYPE_LIGHT && pBit->mLifetime == KillNode)
                {
                    pBit->Die();
                    break;
                }
            }
            break;

        case RAILPOINT:
        case RAILDEF: Rail_KillRail(KillNode); break;

        // Trick objects stay as they are.
        case TRICKOB:
        case GOALOB: break;
        }
    }
}

/**
 * Set the INPUT_SIGNAL flag on every body in a list that belongs to a trigger
 * node.
 *
 * @param pBody Head of the body list to scan.
 * @param NodeIndex Trigger node whose bodies receive the signal.
 */
void SendSignalToNode(CBody *pBody, Sint32 NodeIndex)
{
    for (; pBody != 0; pBody = (CBody *)pBody->mNextItem)
    {
        if (pBody->mNode == NodeIndex) pBody->mInputFlags |= CBody::INPUT_SIGNAL;
    }
}

/**
 * Signal the bodies of every object node in a link list, both baddies and
 * environmental objects.
 *
 * @param pLinkInfo  Link list: a count followed by that many node indices.
 */
void SendSignalToLinks(Uint16 *pLinkInfo)
{
    Uint16 *pLink = pLinkInfo + 1;
    Uint16 NumLinks = *pLinkInfo;
    for (Sint32 i = 0; i < NumLinks; i++, pLink++)
    {
        Sint32 NodeIndex = *pLink;
        Sint16 *pNode = OffsetList[NodeIndex];
        if (*pNode == BADDY || *pNode == SEEDABLEBADDY)
        {
            SendSignalToNode(BaddyList, NodeIndex);
            SendSignalToNode(EnvironmentalObjectList, NodeIndex);
        }
    }
}

/**
 * Suspend the bodies in a list that belong to a trigger node. By mistake, the
 * search goes on in SuspendedList after the first one, so others are missed.
 *
 * @param ppList  Address of the body-list head to scan and update.
 * @param NodeIndex  Trigger node whose bodies are suspended.
 */
void SendSuspend(CBody **ppList, Sint32 NodeIndex)
{
    CBody *pList = *ppList;
    while (pList != 0)
    {
        if (pList->mNode == NodeIndex) pList->Suspend(ppList);
        pList = (CBody *)pList->mNextItem;
    }
}

/**
 * Return the suspended bodies that belong to a trigger node to the lists they
 * were suspended from. By mistake, the search goes on in such a list after the
 * first one, so others are missed.
 *
 * @param NodeIndex  Trigger node whose bodies are reactivated.
 */
void SendUnSuspend(Sint32 NodeIndex)
{
    CBody *pList = SuspendedList;
    while (pList != 0)
    {
        if (pList->mNode == NodeIndex) pList->UnSuspend();
        pList = (CBody *)pList->mNextItem;
    }
}

/**
 * Suspend or reactivate the bodies of every object node in a link list.
 *
 * @param pLinkInfo  Link list: a count followed by that many node indices.
 * @param signaltype  SENDSUSPEND to suspend; any other value reactivates.
 */
void SendSuspendOrActivate(Uint16 *pLinkInfo, Sint32 signaltype)
{
    Uint16 *pLink = pLinkInfo + 1;
    Uint16 NumLinks = *pLinkInfo;
    for (Sint32 i = 0; i < NumLinks; i++, pLink++)
    {
        Sint32 NodeIndex = *pLink;
        Sint16 *pNode = OffsetList[NodeIndex];
        if (*pNode == BADDY || *pNode == SEEDABLEBADDY)
        {
            if (signaltype == SENDSUSPEND)
            {
                SendSuspend(&BaddyList, NodeIndex);
                SendSuspend(&EnvironmentalObjectList, NodeIndex);
            }
            else
            {
                SendUnSuspend(NodeIndex);
            }
        }
    }
}

/**
 * Step past a string in a command list; the next command starts at the next
 * whole halfword.
 *
 * @param pText  First character of the string.
 * @return The command after the string.
 */
Uint16 *SkipString(char *pText)
{
    while (*pText != 0)
    {
        pText++;
    }
    pText++;
    return (Uint16 *)(pText + ((Sint32)pText & 1));
}

/**
 * Step over one command in a trigger command list, including the data that
 * belongs to it. The commands without a name have no effect in the game.
 *
 * By mistake, the data of SETDUALBUFFERSIZE, SPOOLMIDI, MIDICHANNELMUTE,
 * SETREVERBTYPE, SETCAMCOMPLEXMODE and 0xA2 is not stepped over.
 *
 * @param pCommand  Command word to skip.
 * @return The next command, or null at the end marker.
 */
static Uint16 *SkipCommand(Uint16 *pCommand)
{
    switch (*pCommand++)
    {
    case ENDCOMMANDLIST: return 0;

    // Commands followed by one, two or three words.
    case 0x8A:
    case SENDVISIBLE:
    case PLAYSOUND:
    case STOPSOUND:
    case BACKGROUNDON:
    case BACKGROUNDOFF:
    case SETINITIALPULSES:
    case SETGAMELEVEL:
    case IFPULSECOUNT:
    case SETCAMCOLIJSIDE:
    case SETCAMCOLIJBACK:
    case MIDIFADEIN:
    case MIDIFADEOUT:
    case SETCAMMODE:
    case IGNOREBRUCEINPUT:
    case SETCAMCOLIJANGLESIDE:
    case SETCAMCOLIJANGLEBACK:
    case SETOTPUSHBACK:
    case SETCAMPITCHDAMP:
    case SETOTPUSHBACK2:
    case SETSUSPENDDISTANCE:
    case SETCAMYDAMP:
    case IGNOREBRUCEINPUTFREEZE:
    case SETCAREERFLAG:
    case IFCAREERFLAG:
    case IFCAREERGOAL: pCommand++; break;

    case SETCAMANGLE:
    case SETCAMDISTXZ:
    case 0x8B:
    case SETCAMDISTY:
    case SETCAMOFFSETX:
    case SETCAMOFFSETY:
    case SETCAMOFFSETZ:
    case SETCAMZOOM:
    case 0xAE:
    case SETFADECOLOR:
    case SETSKYCOLOR: pCommand += 2; break;

    case SETFOGGINGPARAMS: pCommand += 3; break;

    // Commands followed by a name.
    case 0x73:
    case 0x77:
    case SPOOLIN:
    case SPOOLOUT:
    case SPOOLENV:
    case SETRESTART:
    case SETOBJFILE:
    case SETRESTARTNOMESSAGE:
    case SETRESTART2: pCommand = SkipString((char *)pCommand); break;

    case SETCHEATRESTARTS:
        while (*(char *)pCommand != 0)
            pCommand = SkipString((char *)pCommand);
        pCommand++;
        break;

    case BACKGROUNDCREATE:
    {
        // A checksum, then three angular velocities.
        Uint32 *p_checksum = WHOLE_WORDS(Uint32, pCommand);
        p_checksum++;
        pCommand = (Uint16 *)p_checksum;
        pCommand += AngleWords;
        break;
    }

    case GAPPOLYHIT:
    {
        // The checksum of the other end, then the number of the gap.
        Uint32 *p_checksum = WHOLE_WORDS(Uint32, pCommand);
        p_checksum++;
        pCommand = (Uint16 *)p_checksum;
        pCommand += 1;
        break;
    }

    case SETVISIBILITYINBOX:
        pCommand += 2;
        // Fall through: a list of boxes follows here too.
    case KILLEVERYTHINGINBOX:
        while (*pCommand != TrigBoxesEnd)
        {
            // A box is stored as two corners.
            Sint32 *p_pos = WHOLE_WORDS(Sint32, pCommand);
            p_pos += 6;
            pCommand = (Uint16 *)p_pos;
        }
        pCommand++;
        break;

    // Commands that nothing follows.
    case SENDPULSE:
    case SENDACTIVATE:
    case SENDSUSPEND:
    case SENDSIGNAL:
    case SENDKILL:
    case SENDKILLLOUDLY:
    case 0x66:
    case 0x67:
    case 0x79:
    case 0x7A:
    case SPOOLLOCK:
    case ALLOWXA:
    case DISALLOWXA:
    case SETCAMFOCUSEQUALSTRIPOD:
    case 0xAF: break;

    case ENDIF:
    default: return pCommand;
    }

    return pCommand;
}

/**
 * Allocate the dual buffer that a trigger command asks for. The game no longer
 * uses one, so this does nothing and pPSXDualBuffer stays null.
 *
 * @param Size Size of the buffer in bytes; not read.
 */
void Trig_AllocateDualBuffer(Uint32 Size)
{
}

/**
 * Free the dual buffer, if one is allocated, and clear pPSXDualBuffer.
 */
void Trig_RemoveDualBuffer(void)
{
    if (pPSXDualBuffer != 0)
    {
        Mem_Delete(pPSXDualBuffer);
    }
    pPSXDualBuffer = 0;
}

/**
 * Run a trigger node's list of commands up to its end marker. Commands this
 * function does not know are taken for single words and passed over.
 *
 * @param pCommands  First command of the list.
 * @param Node  Index of the trigger node that owns the list, in OffsetList.
 * @param WaitForSpooling  Nonzero to wait for the files that commands ask for.
 */
static void ExecuteCommandList(Uint16 *pCommands, Sint32 Node, Sint32 WaitForSpooling)
{
    Sint32 NewFoggingParameters = 0;
    Sint32 ZHither, ZDpqMin;
    Uint32 Range;
    SCommandPoint *pCommandPoint = GetCommandPoint(Node);

    while (*pCommands != ENDCOMMANDLIST)
    {
        Uint16 Command = *pCommands++;

        switch (Command)
        {
        case SETCHEATRESTARTS:
            // The names of the restarts for the cheat menu.
            NumCheatRestarts = 0;
            while (*(char *)pCommands != 0)
            {
                char *pName = (char *)pCommands;
                CheatRestarts[NumCheatRestarts++] = pName;
                pCommands = SkipString((char *)pCommands);
            }
            pCommands++;
            break;

        case SETDUALBUFFERSIZE:
            // The script gives the size in thousands of bytes.
            Trig_RemoveDualBuffer();
            Trig_AllocateDualBuffer(*pCommands++ * 1000);
            break;

        case SETRESTART:
        case SETRESTARTNOMESSAGE:
        {
            Sint32 OldRestart = RestartNode;
            Trig_SetRestart(GGame == GAME_HORSE ? HorseRestarts[GHorseRestart] : (char *)pCommands);
            pCommands = SkipString((char *)pCommands);
            if (OldRestart == NO_NODE) break;
            if (RestartNode == OldRestart) break;
            if (Command != SETRESTARTNOMESSAGE)
            {
                Mess_DeleteAll();
            }
            break;
        }

        case SETRESTART2:
            if (GNumberOfPlayers == 2)
            {
                Trig_SetRestart(GGame == GAME_HORSE ? HorseRestarts[GHorseRestart] : (char *)pCommands);
            }
            pCommands = SkipString((char *)pCommands);
            break;

        case SPOOLIN:
            Spool_PSX((char *)pCommands, FILE_PSX, 0, BIGHEAP);
            if (WaitForSpooling)
            {
                Spool_Sync();
            }
            pCommands = SkipString((char *)pCommands);
            break;

        case SPOOLOUT:
            Spool_ClearPSX((char *)pCommands);
            pCommands = SkipString((char *)pCommands);
            break;

        case SPOOLENV:
            Spool_PSX((char *)pCommands, FILE_ENVPSX, 0, BIGHEAP);
            if (WaitForSpooling)
            {
                Spool_Sync();
            }
            pCommands = SkipString((char *)pCommands);
            break;

        case SPOOLLOCK: Spool_Sync(); break;

        case SPOOLMIDI:
            SFX_SpoolInMIDI((char *)pCommands);
            pCommands = SkipString((char *)pCommands);
            break;

        case SETOBJFILE:
            // The file that the level's objects get their models from.
            pCurrentObjFile = (char *)pCommands;
            pCommands = SkipString((char *)pCommands);
            CurrentObjFileRegion = Spool_FindRegion(pCurrentObjFile);
            TheCompetition.TrackSpoolIn(pCurrentObjFile);
            break;

        case KILLEVERYTHINGINBOX:
        {
            CVector min, max;
            while (*pCommands != TrigBoxesEnd)
            {
                Sint32 *p_pos = WHOLE_WORDS(Sint32, pCommands);
                min.vx = *p_pos++ << FRACBITS;
                min.vy = *p_pos++ << FRACBITS;
                min.vz = *p_pos++ << FRACBITS;
                max.vx = *p_pos++ << FRACBITS;
                max.vy = *p_pos++ << FRACBITS;
                max.vz = *p_pos++ << FRACBITS;
                Utils_KillEverythingInBox(min, max);
                pCommands = (Uint16 *)p_pos;
            }
            pCommands++;
            break;
        }

        case 0x8A: pCommands++; break;

        case SETVISIBILITYINBOX:
        {
            Uint16 on = *pCommands++;
            Uint16 in = *pCommands++;
            CVector min, max;
            while (*pCommands != TrigBoxesEnd)
            {
                Sint32 *p_pos = WHOLE_WORDS(Sint32, pCommands);
                min.vx = *p_pos++ << FRACBITS;
                min.vy = *p_pos++ << FRACBITS;
                min.vz = *p_pos++ << FRACBITS;
                max.vx = *p_pos++ << FRACBITS;
                max.vy = *p_pos++ << FRACBITS;
                max.vz = *p_pos++ << FRACBITS;
                if (on >= HideForAll)
                {
                    CBruce *pOldPlayer = pCurrentPlayer;
                    pCurrentPlayer = 0;
                    Utils_SetVisibilityInBox(min, max, on != HideForAll, in);
                    pCurrentPlayer = pOldPlayer;
                }
                else
                {
                    Utils_SetVisibilityInBox(min, max, on, in);
                }
                pCommands = (Uint16 *)p_pos;
            }
            pCommands++;
            break;
        }

        case BACKGROUNDCREATE:
        {
            Uint32 *p_checksum = WHOLE_WORDS(Uint32, pCommands);
            Uint32 checksum = *p_checksum++;
            pCommands = (Uint16 *)p_checksum;
            CSVector ang_vel;
            ang_vel.vx = *pCommands++;
            ang_vel.vy = *pCommands++;
            ang_vel.vz = *pCommands++;
            new CBackground(checksum, ang_vel);
            break;
        }

        case BACKGROUNDON: Backgrnd_On(*pCommands++); break;

        case BACKGROUNDOFF: Backgrnd_Off(*pCommands++); break;

        case SETFOGGINGPARAMS:
            // The fog changes once the whole list has run.
            ZHither = *pCommands++;
            ZDpqMin = *pCommands++;
            Range = *pCommands++;
            NewFoggingParameters = 1;
            break;

        case SETFADECOLOR:
        {
            Uint32 fadecolor = *pCommands++ << 16;
            fadecolor += *pCommands++;
            M3d_FadeColour = fadecolor;
            break;
        }

        case SETSKYCOLOR:
        {
            Uint32 skycolor = *pCommands++ << 16;
            skycolor += *pCommands++;
            Db_SkyColor = skycolor;
            Db_UpdateSky();
            break;
        }

        case GAPPOLYHIT:
        {
            // One end of a gap: finish those waiting for it, then start its own.
            Uint32 *pChecksum = WHOLE_WORDS(Uint32, pCommands);
            Uint32 Checksum = *pChecksum++;
            pCommands = (Uint16 *)pChecksum;
            Sint32 GapType = *pCommands++;
            if (pCurrentPlayer->mInBail || Video_Playing()) break;

            for (Sint32 i = 0; i < CBruce::MAXGAP; i++)
            {
                if (pCurrentPlayer->mGapChecksum[i] != 0 && pCurrentPlayer->mGapChecksum[i] == pCommandPoint->Checksum)
                {
                    pCurrentPlayer->mGapChecksum[i] = 0;
                    SGapTrick *pGapTrick = &GapTricks[pCurrentPlayer->mGapType[i]];
                    if (pGapTrick->Type != SGapTrick::EndOfGaps)
                    {
                        if (pGapTrick->Flags & SGapTrick::GAP_END_ON_RAIL)
                        {
                            pCurrentPlayer->mpGrindGapTrick = pGapTrick;
                            pCurrentPlayer->mGrindGapNode = Node;
                        }
                        else if (pGapTrick->Flags & SGapTrick::GAP_END_IN_MANUAL)
                        {
                            pCurrentPlayer->mpManualGapTrick = pGapTrick;
                            pCurrentPlayer->mManualGapNode = Node;
                        }
                        else
                        {
                            if (pCurrentPlayer->mPhysicsState == PHYSICS_ON_GROUND && !pCurrentPlayer->mManual) pCurrentPlayer->Trick_TakeOff();
                            pCurrentPlayer->Trick_Trick(pGapTrick->Name, -pGapTrick->Score, SpinOpen, pCurrentPlayer->mGapType[i]);
                            pCurrentPlayer->mTrickAwarded = 1;
                            if (pCurrentPlayer->mPhysicsState == PHYSICS_ON_GROUND && !pCurrentPlayer->mManual) pCurrentPlayer->Trick_Land();
                            Career_AwardGap(pGapTrick);
                            SFX_PlayX(SND_GAP, NormalSoundVolume, 0);
                            Trig_SendPulse(Trig_GetLinksPointer(Node));
                        }
                    }
                }
            }

            if (Checksum == 0) break;

            SGapTrick *pGapTrick = GapTricks;
            Sint32 Gap = 0;
            while (pGapTrick->Type != SGapTrick::EndOfGaps && pGapTrick->Type != GapType)
            {
                pGapTrick++;
                Gap++;
            }
            if (pGapTrick->Type != SGapTrick::EndOfGaps)
            {
                Sint32 i;
                for (i = 0; i < CBruce::MAXGAP; i++)
                {
                    if (pCurrentPlayer->mGapChecksum[i] == 0) break;
                }
                if (i == CBruce::MAXGAP)
                {
                    for (i = 0; i < CBruce::MAXGAP; i++)
                        pCurrentPlayer->mGapChecksum[i] = 0;
                    i = 0;
                }
                pCurrentPlayer->mGapChecksum[i] = Checksum;
                pCurrentPlayer->mGapType[i] = Gap;
            }
            break;
        }

        case PLAYSOUND: SFX_PlayX((Sint16)*pCommands++, NormalSoundVolume, 0); break;

        case STOPSOUND: SFX_Stop((Sint16)*pCommands++); break;

        case MIDICHANNELMUTE: SFX_MIDIChannelMute(*pCommands++); break;

        case MIDIFADEIN: SFX_MIDIFadeIn(*pCommands++); break;

        case MIDIFADEOUT: SFX_MIDIFadeOut(*pCommands++); break;

        case SETREVERBTYPE: SFX_SetReverbType(*pCommands++); break;

        case ENDLEVEL: Game_Over(); break;

        case IGNOREBRUCEINPUT:
            // Nothing reads the time that this and the next command set. By mistake,
            // it is taken for a command when there is no skater.
            if (SKATER_FIRST == 0) break;
            SKATER_FIRST->SetIgnoreInputTimer(*pCommands++);
            break;

        case IGNOREBRUCEINPUTFREEZE:
            if (SKATER_FIRST == 0) break;
            SKATER_FIRST->SetIgnoreInputFreezeTimer(*pCommands++);
            break;

        case KILLBRUCE:
        {
            // Put a skater who left the level back at the first linked node.
            if (GEditedPark)
            {
                SFX_PlayX(SND_LEFT_PARK, NormalSoundVolume, 0);
                Sint32 Sounds[3] = {SND_MNUTTER1, SND_MNUTTER2, SND_MNUTTER3};
                SFX_PlayX(Sounds[Rnd(3)], NormalSoundVolume, 0);
            }
            CVector StartPos; // Not used.
            CVector BestStartPos;
            CSVector *pBestAngles = (CSVector *)Trig_GetPosition(BestStartPos, Trig_GetLinksPointer(Node)[1]);
            CBruce *pBruce = pCurrentPlayer;
            pBruce->mPos = BestStartPos;
            pBruce->mVel.vx = 0;
            pBruce->mVel.vy = -4 * ONE;
            pBruce->mVel.vz = 0;
            pBruce->mAcc.vx = 0;
            pBruce->mAcc.vy = 0;
            pBruce->mAcc.vz = 0;
            pBruce->mPos.vy -= 25 * ONE;
            pBruce->Trick_Bail();
            pBruce->mDoingATrick = 0;
            pBruce->mJumpPending = 0;
            pBruce->mJumpStrength = 0;
            pBruce->ResetTrickBuffers();
            pBruce->CancelLastTrick();
            pBruce->mStickToRail = 0;
            pBruce->ResetOrientation();
            pBruce->mAngles = *pBestAngles;
            FudgeAngles(pBruce);
            pBruce->mOldPos = pBruce->mPos;
            pBruce->mSafePos = pBruce->mPos;
            pBruce->mInBail = 0;
            pBruce->mpCamera->StartDeathCam();
            pBruce->mManIsJumping = 0;
            pBruce->mOldPhysicsState = PHYSICS_ON_GROUND;
            pBruce->mPhysicsState = PHYSICS_ON_GROUND;
            pBruce->CSuper::RunAnim(SKATER_ANIM_IDLE, 0, CSuper::END, CSuper::NO_TURN_BACK);
            pBruce->mDoingAScript = 0;
            pBruce->mpManualTrickQueued = 0;
            pBruce->mFlipAfter = 0;
            pBruce->mRotateAfter = 0;
            for (Sint32 i = 0; i < CBruce::MAX_EVENT; i++)
            {
                pBruce->mEventQueue[i].Button = 0;
            }
            // In tag the chased skater becomes "it"; H.O.R.S.E. ends the turn.
            if (GGame == GAME_TAG && pBruce == pTag_NotIt)
            {
                Tag_Swap();
            }
            else if (!Video_Playing())
            {
                pBruce->mPanelData.OutOfBounds();
            }
            if (GGame == GAME_HORSE)
            {
                pBruce->mPlayTime = 0;
            }
            break;
        }

        case IFPULSECOUNT:
            // Go on only at this pulse, otherwise after the end-if.
            if (pCommandPoint->PulsesReceived == *pCommands++) break;
            while (*pCommands != ENDIF)
            {
                pCommands = SkipCommand(pCommands);
            }
            pCommands++;
            break;

        case SETINITIALPULSES:
            // How often the node may pulse its links; only the first one counts.
            if (pCommandPoint->NumPulsesSet == 0)
            {
                pCommandPoint->NumPulses = *pCommands;
                pCommandPoint->NumPulsesSet = 1;
            }
            pCommands++;
            break;

        case SENDPULSE:
            // Pulse the node's links while its count lasts; INFINITE never runs out.
            if (pCommandPoint != 0)
            {
                if (pCommandPoint->NumPulses != 0)
                {
                    Trig_SendPulse(Trig_GetLinksPointer(Node));
                    if (pCommandPoint->NumPulses != INFINITE) pCommandPoint->NumPulses--;
                }
            }
            else
            {
                Trig_SendPulse(Trig_GetLinksPointer(Node));
            }
            break;

        case SENDACTIVATE:
        case SENDSUSPEND: SendSuspendOrActivate(Trig_GetLinksPointer(Node), Command); break;

        case SENDSIGNAL: SendSignalToLinks(Trig_GetLinksPointer(Node)); break;

        case SENDVISIBLE:
            SendVisibleFromNode(Node, *pCommands);
            pCommands++;
            break;

        case SENDKILL: SendKillFromNode(Node, QUIETLY); break;

        case SENDKILLLOUDLY: SendKillFromNode(Node, LOUDLY); break;

        case 0x77:
        case 0xA2: pCommands = SkipString((char *)pCommands); break;

        case SETSUSPENDDISTANCE: SuspendDistance = *pCommands++; break;

        case SETOTPUSHBACK: M3d_OTPushback = *pCommands++; break;

        case SETOTPUSHBACK2: M3d_OTPushback2 = *pCommands++; break;

        case SETCAMFOCUSEQUALSTRIPOD:
            if (CAMERA_FIRST != 0) CAMERA_FIRST->LookAtTripod();
            break;

        case SETCAMZOOM:
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetZoom(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;

        case SETCAMPITCHDAMP:
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetPitchDamper(*pCommands);
            pCommands++;
            break;

        case SETCAMYDAMP:
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetTripodPosYDamper(*pCommands);
            pCommands++;
            break;

        case SETCAMANGLE:
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetCamAngle(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;

        case SETCAMDISTXZ:
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetCamXZDistance(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;

        case SETCAMDISTY:
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetCamYDistance(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;

        case SETCAMOFFSETX:
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetCamXOffset(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;

        case SETCAMOFFSETY:
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetCamYOffset(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;

        case SETCAMOFFSETZ:
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetCamZOffset(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;

        case SETCAMCOLIJSIDE:
            // 0 stops the camera from looking for walls beside it.
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetCollisionRayLR((Sint16)*pCommands);
            pCommands++;
            break;

        case SETCAMCOLIJBACK:
            // The camera keeps this, but does not use it.
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetCollisionRayBack((Sint16)*pCommands);
            pCommands++;
            break;

        case SETCAMCOLIJANGLESIDE:
            // How far the camera turns away from a wall beside it.
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetCollisionAngLR(*pCommands);
            pCommands++;
            break;

        case SETCAMCOLIJANGLEBACK:
            // The camera keeps this, but does not use it.
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetCollisionAngBack(*pCommands);
            pCommands++;
            break;

        case SETCAMMODE:
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetMode((ECameraMode)*pCommands);
            pCommands++;
            break;

        case SETCAMCOMPLEXMODE:
            if (CAMERA_FIRST != 0) CAMERA_FIRST->SetComplexMode(*pCommands);
            pCommands++;
            break;

        case SETGAMELEVEL: CurrentGameLevel = *pCommands++; break;

        case ALLOWXA:
        case DISALLOWXA: break;

        case 0x8B:
        case 0xAE: pCommands += 2; break;

        case SETCAREERFLAG:
        {
            Uint16 Flag = *pCommands++;
            if (!Video_Playing())
            {
                Career_GetCharacterProgress(GSkater[0]->mSkaterType)->Medals[GLevel] |= 1 << Flag;
            }
            break;
        }

        case IFCAREERFLAG:
        {
            // Go on only if the career has the flag, otherwise after the end-if.
            // A replay has the flags of the career it was recorded in.
            Uint16 Flag = *pCommands++;
            Sint32 Flags;
            if (Video_Playing())
                Flags = GVideoFlagMask;
            else
                Flags = Career_GetCharacterProgress(GSkater[0]->mSkaterType)->Medals[GLevel];
            Flags >>= Flag;
            if (Flags & 1) break;
            while (*pCommands != ENDIF)
            {
                pCommands = SkipCommand(pCommands);
            }
            pCommands++;
            break;
        }

        case IFCAREERGOAL:
        {
            // Go on only if the career has the goal, otherwise after the end-if.
            Uint16 Goal = *pCommands++;
            if ((Career_GetCharacterProgress(GSkater[0]->mSkaterType)->GoalMask[GLevel] >> Goal) & 1) break;
            while (*pCommands != ENDIF)
            {
                pCommands = SkipCommand(pCommands);
            }
            pCommands++;
            break;
        }

        default: break;
        }
    }

    if (NewFoggingParameters != 0)
    {
        M3dInit_SetFoggingParams(ZHither, ZDpqMin, Range);
    }
}

/**
 * List the names of the level's restarts for the cheat menu, and those of the
 * restarts that a game of Horse uses, whose names begin with "Ho_". An edited
 * park without any of those uses its first restart.
 */
static void Trig_ScanRestart(void)
{
    CVector Position;

    NumCheatRestarts = 0;
    for (Sint32 i = 0; i < NumNodes; i++)
    {
        if (*OffsetList[i] == RESTART)
        {
            char *pName = (char *)Trig_GetPosition(Position, i);
            pName += sizeof(CSVector);
            CheatRestarts[NumCheatRestarts++] = pName;
        }
        if (NumCheatRestarts == MaxCheatRestarts) break;
    }

    NumHorseRestarts = 0;
    for (Sint32 i = 0; i < NumNodes; i++)
    {
        if (*OffsetList[i] == RESTART)
        {
            char *pName = (char *)Trig_GetPosition(Position, i);
            pName += sizeof(CSVector);
            if (pName[0] == 'H' && (pName[1] == 'o' || pName[1] == 'O') && pName[2] == '_') HorseRestarts[NumHorseRestarts++] = pName;
        }
    }

    if (NumHorseRestarts == 0 && GEditedPark)
    {
        NumHorseRestarts = 1;
        HorseRestarts[0] = CheatRestarts[0];
    }
}

/**
 * List the level's restarts and run its start-up command nodes. A two-player
 * game runs the command lists of the two-player start nodes; when there are
 * none, or in a one-player game, the ordinary start nodes run instead. These
 * command lists wait for any spooling they start.
 */
void Trig_InitialParseTRGFile(void)
{
    TheCompetition.mSpoolIndex = 0;
    Trig_ScanRestart();
    RestartNode = NO_NODE;
    Sint32 Found = 0;
    if (GNumberOfPlayers == 2)
    {
        for (Sint32 i = 0; i < NumNodes; i++)
        {
            Sint16 *pNode = OffsetList[i];
            if (*pNode == AUTOEXEC2)
            {
                Found = 1;
                ExecuteCommandList((Uint16 *)(pNode + 1), i, 1);
            }
        }
    }

    if (Found == 0)
    {
        for (Sint32 i = 0; i < NumNodes; i++)
        {
            Sint16 *pNode = OffsetList[i];
            if (*pNode == AUTOEXEC) ExecuteCommandList((Uint16 *)(pNode + 1), i, 1);
        }
    }
}

/**
 * Make what the nodes of the loaded trigger file stand for at the start of a
 * level. BADDY nodes with the CREATEDATSTART flag, and power-up nodes whose
 * first word after the position is PowerUpAtStart, create their objects;
 * seedable objects wait. Command points register their own command list, and
 * crates and barrels a list that pulses their links. Trick objects, camera
 * points and lights are made too. The names of all restarts are then listed.
 */
void Trig_ParseTRGFile(void)
{
    // Video_StartupStuff always returns 0, so this never leaves here.
    if (GEditedPark == 0 && Video_StartupStuff()) return;
    Trig_ScanRestart();
    if (Status != STATUS_ENDHEATLADDER) Career_CountThings();

    for (Sint32 i = 0; i < NumNodes; i++)
    {
        Sint16 *pNode = OffsetList[i];

        switch (*pNode)
        {
            Uint32 checksum;

        case SEEDABLEBADDY:
            // The flag is looked up, but these objects always wait for a pulse.
            GetFlag(CREATEDATSTART, (Uint8 *)(pNode + ObjectNodeLinks + 1 + pNode[ObjectNodeLinks]));
            break;
        case BADDY:
            if (GetFlag(CREATEDATSTART, (Uint8 *)(pNode + ObjectNodeLinks + 1 + pNode[ObjectNodeLinks]))) Trig_CreateObject(i);
            break;
        case POWRUP:
        {
            CVector Pos;
            if (*Trig_GetPosition(Pos, i) == PowerUpAtStart) Trig_CreateObject(i);
            break;
        }
        case COMMANDPOINT:
            SKIP_TO_CHECKSUM(pNode);
            checksum = *(Uint32 *)pNode;
            pNode += 2;
            CreateCommandPoint(checksum, i, (Uint16 *)pNode);
            break;
        case CRATE:
        case BARREL:
        {
            static Uint16 CrateCommands[] = {SENDPULSE, ENDCOMMANDLIST};
            SKIP_TO_CHECKSUM(pNode);
            checksum = *(Uint32 *)pNode;
            CreateCommandPoint(checksum, i, CrateCommands);
            break;
        }
        case LIGHT:
        {
            CVector Pos;

            // Clip distance, inner and fringe radii, amplitude, then the two colors.
            Uint16 *pStuff = Trig_GetPosition(Pos, i);
            UseCacheForBits = 0;
            new CLight(Pos, i, pStuff[0], pStuff[1], pStuff[2], pStuff[3], pStuff[4], pStuff[5], pStuff[6], pStuff[7], pStuff[8], pStuff[9]);
            UseCacheForBits = 1;
            break;
        }
        case TRICKOB:
        case GOALOB: new CTrickOb(i, 0); break;
        case CAMPT: CamPt_New(i); break;
        }
    }

    Trig_ClearTrigMenu();
    for (Sint32 i = 0; i < NumNodes; i++)
    {
        Sint16 *pNode = OffsetList[i];
        if (*pNode == RESTART)
        {
            CVector Dummy;
            char *pNodeName = (char *)Trig_GetPosition(Dummy, i);
            pNodeName += sizeof(CSVector);
            MenuFilenamePointers[NumTrigMenuEntries++] = pNodeName;
        }
    }
}

/** Gaps of the level being played. */
SGapTrick *GapTricks = 0;

/** Regions of the files with the models of bits, the level, items and medals. */
Uint8 CurrentBitsFileRegion = 0;
Uint8 CurrentObjFileRegion = 0;
Uint8 CurrentItemsFileRegion = 0;
Uint8 CurrentMedalsFileRegion = 0;

/**
 * Get the links of a trigger node: their number, then the nodes they lead to.
 *
 * @param node  Index of the trigger node in OffsetList; it must be of a type with links.
 * @return Number of links, in front of the links themselves. Nothing is returned
 *         for other types.
 */
Uint16 *Trig_GetLinksPointer(Sint32 node)
{
    Uint16 *pNode = (Uint16 *)OffsetList[node];

    switch (*pNode)
    {
    case BADDY: return pNode + ObjectNodeLinks;
    case POWRUP: return pNode + PowerUpNodeLinks;
    case CRATE:
    case POINT:
    case COMMANDPOINT:
    case RESTART:
    case BARREL:
    case RAILPOINT:
    case RAILDEF:
    case TRICKOB:
    case CAMPT:
    case GOALOB:
    case SCRIPTPOINT:
    case CAMERAPATH: return pNode + NodeLinks;
    }
}

/**
 * Read the position of a trigger node, which each type of node keeps in another
 * place, as fixed-point numbers. The node must be of a type with a position.
 *
 * @param pos  Receives the node position.
 * @param node  Index of the trigger node in OffsetList.
 * @return Pointer past the position words (angles/data that follow).
 */
Uint16 *Trig_GetPosition(CVector &pos, Sint32 node)
{
    Uint16 *pNode = (Uint16 *)OffsetList[node];
    Uint16 *pPos;
    Sint32 *pLong;
    Uint8 *pFlags;

    switch (*pNode)
    {
    case BADDY:
    case SEEDABLEBADDY:
        // The position follows the links and the flags.
        pFlags = (Uint8 *)(pNode + ObjectNodeLinks + 1 + pNode[ObjectNodeLinks]);
        while (*pFlags != TrigFlagsEnd)
            pFlags++;
        pLong = WHOLE_WORDS(Sint32, pFlags + 1);
        pos.vx = pLong[0] << FRACBITS;
        pos.vy = pLong[1] << FRACBITS;
        pos.vz = pLong[2] << FRACBITS;
        break;
    case POINT:
    case RESTART:
    case RAILPOINT:
    case RAILDEF:
    case CAMPT:
    case SCRIPTPOINT:
    case CAMERAPATH:
        pPos = pNode + NodeHeaderWords + pNode[NodeLinks];
        pLong = WHOLE_WORDS(Sint32, pPos);
        pos.vx = pLong[0] << FRACBITS;
        pos.vy = pLong[1] << FRACBITS;
        pos.vz = pLong[2] << FRACBITS;
        break;
    case POWRUP:
        pPos = pNode + PowerUpNodeLinks + 1 + pNode[PowerUpNodeLinks];
        pLong = WHOLE_WORDS(Sint32, pPos);
        pos.vx = pLong[0] << FRACBITS;
        pos.vy = pLong[1] << FRACBITS;
        pos.vz = pLong[2] << FRACBITS;
        break;
    case LIGHT:
    case OFFLIGHT:
        pLong = WHOLE_WORDS(Sint32, pNode + 1);
        pos.vx = pLong[0] << FRACBITS;
        pos.vy = pLong[1] << FRACBITS;
        pos.vz = pLong[2] << FRACBITS;
        break;
    }
    return (Uint16 *)(pLong + 3);
}
