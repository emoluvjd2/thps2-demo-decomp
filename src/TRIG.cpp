// TRIG.cpp -- Level triggers: loads the TRG file of a level, makes what its nodes
// stand for, and runs the lists of commands of its command points and restarts.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "RAIL.h"
#include "CAMPT.h"
#include "MAIN.h"
#include "BADDY.h"
#include "CBADDY.h"
#include "MECH.h"
#include "M3D.h"
#include "TRIGSTATE.h"
#include "CURRENTOBJFILE.h"
#include "CAMERALIST.h"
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
#include <STDIO.H>
#include "DBAPI.h"
#include "ANGLE.h"

/**
 * A command point: the command list run when a skater touches an environment
 * model, linked into its checksum's hash chain and the command-point list.
 */
struct SCommandPoint {
    Uint16 *pCommands;
    Uint8 Collision;
    Uint8 Executed;
    Uint8 NumPulsesSet;
    Uint8 PulsesReceived;
    Uint16 NumPulses;
    Uint16 NodeIndex;
    Uint32 Checksum;
    SCommandPoint *pNextSimilar;
    SCommandPoint *pNext;
};

/** Gaps of all levels: number, score and name. */
SGapTrick GapTricks[304] = {
    {0, 250, "[WIMPY GAP]"},
    {1, 500, "[GAP]"},
    {2, 1000, "[PHAT GAP]"},
    {1001, 200, "[TRANSFER]"},
    {1005, 600, "[TAXI GAP]"},
    {1006, 100, "[KICKER GAP]"},
    {1007, 300, "[OVER THE PIPE]"},
    {1008, 300, "[SECRET ROOM]"},
    {1009, 400, "[FACEPLANT]"},
    {1010, 1000, "[ACID DROP]"},
    {1100, 10, "[10 Feet]"},
    {1101, 10, "[20 Feet]"},
    {1102, 10, "[30 Feet]"},
    {1103, 10, "[40 Feet]"},
    {1104, 10, "[50 Feet]"},
    {1105, 10, "[60 Feet]"},
    {1106, 10, "[70 Feet]"},
    {1107, 10, "[80 Feet]"},
    {1108, 10, "[90 Feet]"},
    {1109, 10, "[100 Feet]"},
    {1200, 1000, "[WHOOP GAP]"},
    {1201, 100, "[WALL GAP]"},
    {1202, 100, "[OVER THE BOX]"},
    {1203, 2000, "[OVER THE RAFTERS]"},
    {1204, 700, "[OVER THE PIPE]"},
    {1205, 500, "[POOL HIP]"},
    {1206, 700, "[POOL 2 WALKWAY]"},
    {1207, 250, "[HP TRANSFER]"},
    {1300, 1000, "[BRIDGE GAP]"},
    {1301, 700, "[VERT WALL GAP]"},
    {1302, 700, "[TWINKIE TRANSFER]"},
    {1303, 800, "[OVER DA POOL]"},
    {2000, 500, "[ROOF 2 ROOF GAP]"},
    {2001, 1000, "[SWIM TEAM GAP]"},
    {2002, 125, "[AWNING GAP]"},
    {2003, 50, "[GARBAGE OLLIE]"},
    {2004, 750, "[ROOF TO AWNING GAP]"},
    {2005, 250, "[DITCH SLAP]"},
    {2006, 750, "[OVER THE AIR CONDITIONER]"},
    {2007, 1000, "[OVER A FOOTBRIDGE]"},
    {2008, 500, "[PARK GAP]"},
    {2009, 250, "[MINI GAP]"},
    {2010, 100, "[PLANTER GAP]"},
    {2011, 100, "[KICKER GAP]"},
    {2100, 100, "[SS NORAIL GAP 1]"},
    {2101, 100, "[SS NORAIL GAP 2]"},
    {2102, 100, "[SS NORAIL GAP 3]"},
    {2103, 100, "[SS NORAIL GAP 4]"},
    {2104, 100, "[SS NORAIL GAP 5]"},
    {2105, 100, "[SS NORAIL GAP 6]"},
    {2106, 100, "[SS NORAIL GAP 7]"},
    {2107, 100, "[SS NORAIL GAP 8]"},
    {2108, 100, "[SS NORAIL GAP 9]"},
    {2109, 100, "[SS NORAIL GAP 10]"},
    {2300, 250, "[OVER A 16 STAIR SET]"},
    {2301, 2000, "[OVER A HUGE 32 STAIR GAP]"},
    {2302, 500, "[]"},
    {2303, 500, "[SKATER ESCALATOR GAP]"},
    {2304, 2500, "[32 STEPS OFF A MEZZANINE]"},
    {2305, 100, "[THE FLYING LEAP]"},
    {2306, 100, "[PLANTER GAP]"},
    {2307, 250, "[RAMP GAP]"},
    {2308, 250, "[GOING UP GAP]"},
    {2309, 250, "[GOING DOWN GAP]"},
    {2310, 250, "[FOUNTAIN GAP]"},
    {2400, 250, "[PIGEON SHIT GAP]"},
    {2500, 500, "[LOVE FOUNTAIN GAP]"},
    {2501, 500, "[CHILLIN' ON THE BALCONY]"},
    {2502, 100, "[LOVE STAIR SET]"},
    {2503, 100, "[UP THE SMALL STEP SET]"},
    {2504, 100, "[BENCH GAP]"},
    {2505, 250, "[PHILLYSIDE HP TRANSFER]"},
    {2506, 500, "[SPECTRUM SET]"},
    {2507, 500, "[SHOT...]"},
    {2508, 500, "[SCORE...]"},
    {2509, 500, "[AND THE CROWD GOES WILD!!!]"},
    {2510, 100, "[WORLDS MOST OBVIOUS GAP]"},
    {2600, 250, "[RAGING GORGE GAP]"},
    {2602, 1000, "[HUGE WATER HAZARD GAP]"},
    {2603, 50, "[50 FEET]"},
    {2604, 100, "[100 FEET]"},
    {2605, 150, "[150 FEET]"},
    {2606, 200, "[200 FEET]"},
    {2607, 250, "[250 FEET]"},
    {2609, 250, "[SMALL WATER HAZARD GAP]"},
    {2610, 500, "[BIG WATER HAZARD GAP]"},
    {2611, 25, "[25 FEET]"},
    {2612, 75, "[75 FEET]"},
    {2613, 125, "[125 FEET]"},
    {2614, 175, "[175 FEET]"},
    {2615, 225, "[225 FEET]"},
    {3000, 250, "[OVER THE GATE]"},
    {3001, 500, "[OVER THE CROSSBAR]"},
    {3002, 100, "[MAIN HIP]"},
    {3003, 100, "[BIG BOWL HIP]"},
    {3004, 500, "[FREAKIN' HUGE HIP]"},
    {3005, 200, "[DUMPSTER POP]"},
    {3006, 250, "[TABLE POP]"},
    {3007, 250, "[2 THE BOX]"},
    {3008, 250, "[OVER THE TABLE]"},
    {3009, 250, "[OVER THE SPEAKERS]"},
    {3010, 250, "[OVER THE DUMPSTER]"},
    {3011, 250, "[BOX 2 BOX ACTION]"},
    {3012, 500, "[OVER THE BOX]"},
    {3013, 5000, "[HUMPTEY HUMPS!!!]"},
    {3014, 150, "[SHORTY DUMPSTER POP]"},
    {3015, 150, "[SHORTY TABLE POP]"},
    {3016, 150, "[SHORTY SPEAKER POP]"},
    {3017, 100, "[SPEAKERS POP]"},
    {3018, 100, "[OVER THE LIL' 4]"},
    {3019, 250, "[UP THE LIL' 4]"},
    {3020, 500, "[BIG OL' STANKY GAP]"},
    {3021, 250, "[WATER UP LE BACKSIDE]"},
    {3022, 1000, "[BIG MOUTH GAP]"},
    {3023, 250, "[UP!]"},
    {3024, 500, "[UP!!]"},
    {3025, 1000, "[AND AWAY!!!]"},
    {3300, 500, "[LEAP OF FAITH!]"},
    {3600, 500, "[MUSKA'S GAP']"},
    {3601, 100, "[TABLE POP]"},
    {4000, 250, "[DROPPING IN ON TONY]"},
    {4001, 1000, "[UP 2 COMBI]"},
    {4002, 50, "[DOWN TO TONYS ISLAND]"},
    {4003, 50, "[DOWN TO TONYS ISLAND]"},
    {4004, 1500, "[SNAKE GAP]"},
    {4005, 1500, "[SNAKE GAP]"},
    {4006, 1500, "[SNAKE GAP]"},
    {4007, 2000, "[SNAKE GAP]"},
    {4008, 2000, "[SNAKE GAP]"},
    {4009, 2000, "[SNAKE GAP]"},
    {4010, 300, "[GAP]"},
    {4011, 150, "[GAP]"},
    {4012, 500, "[GAP]"},
    {4013, 50, "[GAP]"},
    {4014, 300, "[GAP]"},
    {4015, 2000, "[TIGHT LANDING]"},
    {4016, 100, "[SAN DIEGUITO TEN SET]"},
    {4017, 400, "[BIG FAT GRASSY ASS]"},
    {4018, 50, "[GRASSY ASS]"},
    {4019, 2000, "[FEED ME!!!]"},
    {4020, 0, "[NO SOUP FOR YOU!!!]"},
    {4021, 0, "[DON'T LOOK DOWN!!!]"},
    {4022, 0, "[GIVE IT UP! TAKE UP ROLLERBLADING!]"},
    {4023, 500, "[PUSSY SNAKE GAP]"},
    {4024, 500, "[PUSSY SNAKE GAP]"},
    {4025, 500, "[PUSSY SNAKE GAP]"},
    {4026, 300, "[GAP]"},
    {4027, 300, "[GAP]"},
    {4028, 1000, "[GAP]"},
    {4029, 1000, "[OVER THE DOME]"},
    {4030, 1000, "[CLEARING THE SWINGS]"},
    {4031, 1000, "[GAP]"},
    {4032, 1000, "[TUNNEL OF LUVIN]"},
    {11000, 250, "[CHANNEL GAP]"},
    {11001, 200, "[KICKER 2 LEDGE]"},
    {11002, 1000, "[GAP]"},
    {11100, 100, "[FREAKIN POOL GRIND]"},
    {11101, 100, "[GAP]"},
    {11102, 100, "[GAP]"},
    {11200, 1000, "[ROLL IN CHANNEL GAP]"},
    {11201, 500, "[CHANNEL GAP]"},
    {12000, 1000, "[HALL PASS GAP]"},
    {12001, 1000, "[GAP]"},
    {12002, 1000, "[GAP]"},
    {12100, 100, "[SS EITHER GAP 1]"},
    {12101, 100, "[SS EITHER GAP 2]"},
    {12102, 100, "[SS EITHER GAP 3]"},
    {12103, 100, "[SS EITHER GAP 4]"},
    {12104, 100, "[SS EITHER GAP 5]"},
    {12105, 100, "[SS EITHER GAP 6]"},
    {12106, 100, "[SS EITHER GAP 7]"},
    {12107, 100, "[SS EITHER GAP 8]"},
    {12108, 100, "[SS EITHER GAP 9]"},
    {12109, 100, "[SS EITHER GAP 10]"},
    {12400, 100, "[WELCOME TO BROOKLYN BANKS]"},
    {12500, 500, "[GRIND UP DEM STAIRS]"},
    {12501, 500, "[SHREDDIN UP THE SPECTRUM SET]"},
    {13000, 1000, "[GAP]"},
    {13001, 1000, "[GAP]"},
    {13002, 1000, "[GAP]"},
    {14000, 1000, "[GAP]"},
    {21000, 200, "[BIG RAIL]"},
    {21001, 300, "[DECK 2 RAIL]"},
    {21002, 500, "[TAXI 2 LEDGE]"},
    {21003, 1000, "[TAXI 2 RAIL]"},
    {21004, 200, "[KICKER 2 LEDGE]"},
    {21005, 500, "[MONSTER GRIND]"},
    {21006, 200, "[HIGH RAIL]"},
    {21007, 3000, "[HOLY SHI...]"},
    {21008, 400, "[TRANSITION GRIND]"},
    {21200, 100, "[KICKER 2 EDGE]"},
    {21201, 200, "[BS GRIND]"},
    {21202, 750, "[RAIL 2 RAIL TRANSFER]"},
    {21203, 500, "[BILLBOARD GRIND]"},
    {21204, 3000, "[DIRTY RAIL]"},
    {21205, 2000, "[DEATH GRIND]"},
    {21300, 1000, "[TRIPLE RAIL]"},
    {21301, 800, "[BRIDGE GRIND]"},
    {21302, 1000, "[HAWK BRIDGE GRIND]"},
    {21400, 1000, "[RAFTER RAIL]"},
    {21401, 1000, "[PIPE 2 BOX GRIND]"},
    {21402, 500, "[LIGHT GRIND]"},
    {21403, 700, "[WALKWAY RAIL TRANS]"},
    {21404, 1000, "[POOL RAIL TRANS]"},
    {21500, 1000, "[ET GRIND]"},
    {21501, 1000, "[BHOUSE RAIL]"},
    {21502, 2000, "[POOL GRIND]"},
    {21503, 800, "[DECK GRIND]"},
    {21504, 2000, "[MB EMERSON GRIND]"},
    {22000, 250, "[DUMPSTER RAIL GAP]"},
    {22001, 500, "[PLAYGROUND RAIL]"},
    {22002, 750, "[RAIL TO RAIL TRANSFER]"},
    {22003, 1000, "[HUGE RAIL]"},
    {22004, 2500, "[LONG ASS RAIL]"},
    {22005, 250, "[FUNBOX TO RAIL TRANSFER]"},
    {22006, 500, "[FUNBOX TO TABLE TRANSFER]"},
    {22007, 50, "[GIMME GAP]"},
    {22008, 500, "[HANDICAP RAMP RAIL]"},
    {22100, 100, "[SS MUST GAP 1]"},
    {22101, 100, "[SS MUST GAP 2]"},
    {22102, 100, "[SS MUST GAP 3]"},
    {22103, 100, "[SS MUST GAP 4]"},
    {22104, 100, "[SS MUST GAP 5]"},
    {22105, 100, "[SS MUST GAP 6]"},
    {22106, 100, "[SS MUST GAP 7]"},
    {22107, 100, "[SS MUST GAP 8]"},
    {22108, 100, "[SS MUST GAP 9]"},
    {22109, 100, "[SS MUST GAP 10]"},
    {22300, 1000, "[COFFEE GRIND]"},
    {22301, 500, "[FOR THE WHOLE ATRIUM]"},
    {22302, 500, "[RAIL COMBO]"},
    {22400, 100, "[BENCH-HOPPIN]"},
    {22401, 100, "[GET OFF OUR STATUE!]"},
    {22402, 100, "[YOULL HURT YOURSELF!!!]"},
    {22403, 100, "[PARKS CLOSED AFTER DARK, KID]"},
    {22404, 100, "[PARKING METER GAP]"},
    {22405, 100, "[CENTRAL PARK CRACK DEALER GAP]"},
    {22406, 100, "[GO ASK ALICE]"},
    {22407, 100, "[YOU LUCKY FUCKER]"},
    {22500, 500, "[HOLY SH#! - YOU MADE IT TO THE CORNER?]"},
    {22501, 500, "[VISITOR CENTER RAIL TRANSFER]"},
    {22502, 750, "[TELEPHONE CO. GAP]"},
    {22503, 750, "[WORLDS SECOND MOST OBVIOUS GAP]"},
    {22601, 1500, "[NEVERSOFT ELEC CO GAP]"},
    {23000, 2000, "[DOWN THE SPIRAL]"},
    {23001, 250, "[LOMBARD LEDGE]"},
    {23002, 500, "[HUBBA LEDGE]"},
    {23003, 750, "[HOOK RAIL]"},
    {23004, 500, "[RAIL 2 RAIL]"},
    {23005, 250, "[BACKWOODS LEDGE]"},
    {23006, 500, "[BENDY'S LIP]"},
    {23007, 3000, "[ARE YOU KIDDING?]"},
    {23100, 250, "[RAIL 2 LEDGE]"},
    {23101, 250, "[LEDGE 2 RAIL]"},
    {23102, 2000, "[LAMP STOMP]"},
    {23103, 250, "[LAMP 2 RAIL]"},
    {23104, 50, "[RAIL 2 RAIL]"},
    {23105, 2000, "[KNUCKLIN' FUTS!!!]"},
    {23106, 250, "[CROSSBAR 2 LAMP]"},
    {23107, 1000, "[DUMPSTER STOMP]"},
    {23108, 1000, "[KINK CLANK]"},
    {23109, 1000, "[BUMP 'N' GRIND]"},
    {23110, 1000, "[KINK STOMP]"},
    {23600, 500, "[BENCH TRIPPIN']"},
    {23601, 500, "[LEDGE 2 LEDGE]"},
    {24000, 2000, "[RADRAMP 2 SNAKERUN]"},
    {24001, 400, "[RAIL 2 RAIL]"},
    {24002, 250, "[RAIL 2 RAIL]"},
    {24003, 1000, "[UP 2 PIPE RAIL]"},
    {24004, 2000, "[LONGRAIL]"},
    {24005, 50, "[RAIL 2 RAIL]"},
    {24006, 300, "[RAIL 2 RAIL]"},
    {24007, 300, "[RAIL 2 RAIL]"},
    {24008, 75, "[RAIL 2 RAIL]"},
    {24009, 500, "[RAIL 2 RAIL]"},
    {24010, 1000, "[RAIL 2 RAIL 2 RAIL]"},
    {24011, 2000, "[OFF THE ROOF 2 RAIL]"},
    {24012, 4000, "[TIME 2 FEED THE VOLCANO!!!]"},
    {24013, 600, "[GAP 2 RAIL]"},
    {24014, 1000, "[OUT THE WINDOW 2 RAIL]"},
    {24015, 500, "[GAP 2 RAIL]"},
    {24016, 600, "[DOWN 2 RAIL]"},
    {24017, 2000, "[RAIL SERIES]"},
    {24018, 900, "[HALF RAIL SERIES]"},
    {24019, 900, "[HALF RAIL SERIES]"},
    {24020, 2000, "[TOP OF DA WORLD MA!!!]"},
    {24021, 2000, "[PLANK RAIL SERIES]"},
    {24022, 450, "[RAIL 2 RAIL]"},
    {24023, 2000, "[SWINGING THE SET]"},
    {24024, 2000, "[RAIL SERIES]"},
    {24025, 900, "[RAIL]"},
    {24026, 900, "[RAIL]"},
    {24027, 350, "[RAIL 2 RAIL]"},
    {24028, 200, "[RAIL 2 RAIL]"},
    {24029, 200, "[RAIL 2 RAIL]"},
    {24030, 300, "[RAIL 2 RAIL]"},
    {24031, 300, "[RAIL 2 RAIL]"},
    {24032, 2000, "[LONG ASS RAIL RUN]"},
    {24033, 700, "[CANT RAIL THE BIG ONE EH?]"},
    {24034, 1500, "[KICKER 2 RAIL]"},
    {24035, 1500, "[KICKER 2 RAIL]"},
    {24036, 1500, "[KICKER 2 RAIL 2 RAIL]"},
    {24037, 300, "[CHIN RAIL SERIES]"},
    {-1, 0, 0},
};

/** Restarts that a level can have. */
enum { MaxTrigMenuEntries = 40 };

/** Names of the restarts of the level, of those for a game of Horse, and all of them again. */
char *CheatRestarts[MaxCheatRestarts] = {0};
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
static SCommandPoint *CommandPoints = 0;
Sint32 TotalCommandPointMemory = 0;

enum { CommandPointBucketCount = 256, CommandPointBucketMask = CommandPointBucketCount - 1 };
/** Command points by the low byte of their checksum. */
static SCommandPoint *HashTable[CommandPointBucketCount];

/** Trigger commands that have an effect or a length of their own. */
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
    SPOOLLOCK = 0x81, // Wait for the files that are being loaded.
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
    ENDIF = 0x95,
    MIDICHANNELMUTE = 0x96,
    SETDUALBUFFERSIZE = 0x97,
    KILLBRUCE = 0x98, // Put a skater who left the level back.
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
    SETFADECOLOR = 0xC8,
    GAPPOLYHIT = 0xC9, // The skater touches one end of a gap.
    SETSKYCOLOR = 0xCA,
    ENDCOMMANDLIST = 0xFFFF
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

static void ExecuteCommandList(
    Uint16 *pCommands, Sint32 Node, Sint32 WaitForSpooling);

/**
 * Empty the list of the level's restarts, which Trig_ParseTRGFile fills with
 * the names it finds in the trigger file.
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
    SCommandPoint *pNewCommandPoint =
        (SCommandPoint *)Mem_New(sizeof(SCommandPoint), SMALLHEAP, 1);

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
        TotalCommandPointMemory -=
            sizeof(SCommandPoint) + MemAllocationOverhead;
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
    if (Node != NO_NODE && *OffsetList[Node] == COMMANDPOINT)
    {
        SCommandPoint *pCP = CommandPoints;
        while (pCP != 0)
        {
            if (pCP->NodeIndex == Node)
                return pCP;
            pCP = pCP->pNext;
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
    SCommandPoint *pCP = CommandPoints;
    while (pCP != 0)
    {
        pCP->Collision &= ~Player;
        pCP = pCP->pNext;
    }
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
        if ((pCP->Executed & Player) && !(pCP->Collision & Player))
            pCP->Executed &= ~Player;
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
            if (Utils_CompareStrings(
                    (char *)Trig_GetPosition(Dummy, i) + sizeof(CSVector), pName, CompareWholeString))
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
    pBruce->mAngles.vy =
        (pBruce->mAngles.vy + HalfTurn) &
        AngleMask;
    Temp1.vx = -ONE;
    Temp1.vy = 0;
    Temp1.vz = 0;
    Utils_RotateY(Temp2, Temp1,
                  pBruce->mAngles.vy);
    pBruce->mRotationMatrix.m[0][0] = Temp2.vx;
    pBruce->mRotationMatrix.m[1][0] = Temp2.vy;
    pBruce->mRotationMatrix.m[2][0] = Temp2.vz;
    Temp1.vx = 0;
    Temp1.vy = 0;
    Temp1.vz = -ONE;
    Utils_RotateY(Temp2, Temp1,
                  pBruce->mAngles.vy);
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
        CBruce *pBruce = (CBruce *)MechListCopy;
        pBruce->mPos = StartPos;
        pBruce->mOldPos = StartPos;
        pBruce->mAngles = *pAngles;
        FudgeAngles(pBruce);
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
                if (Utils_CompareStrings(
                        (char *)Trig_GetPosition(Dummy, i) + sizeof(CSVector), "RE_2P", CompareWholeString))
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
 * turning each node offset into an address. When the last node is an
 * end node the allocation is shrunk to end just past it, and the kept size
 * is stored in TrigFileSize.
 *
 * @param Name  Base filename loaded with the `.trg` extension.
 */
void Trig_LoadTRG(char *Name)
{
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

/**
 * Build a trigger file in memory instead of loading one. Nothing calls it, so
 * only its messages are left in the game, and the rest is unknown: this is a
 * best guess.
 */
void Trig_FakeTRG(void)
{
    printf("\nEnter Trig_FakeTRG\n");
    printf("Trig_FakeTRG 1\n");
    printf("Trig_FakeTRG 2\n");
    printf("Exit Trig_FakeTRG\n");
}

/** Buffer that a trigger command asks for; nothing ever allocates it. */
static Uint32 *pPSXDualBuffer = 0;

Sint32 TrigFileSize;

/**
 * Search a trigger node's flag list, up to its TrigFlagsEnd, for a flag identifier.
 *
 * @param flag  Flag identifier to search for.
 * @param pFlags  First byte of the flag list.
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
 * @param pFlags  First byte of the flag list.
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
#define SKIP_TO_CHECKSUM(pNode)                                               \
    pNode++;                                                                  \
    pNode += *pNode + 1;                                                      \
    if ((Sint32)pNode & 2)                                                    \
        pNode++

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

    switch (NodeType)
    {
        Sint32 LifeTime;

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
        case SCRIPTONLYBADDY:
            NewObject = new CScriptOnlyBaddy(pInfo, NodeIndex);
            break;
        case PLATFORM:
            NewObject = new CPlatform(pInfo, NodeIndex);
            break;
        case CAR_TAXI:
        case CAR_POLICE:
        case CAR_VAN:
        case CAR_CABLE:
        case CAR_KART:
        case CAR_MAR:
            NewObject = new CCar(pInfo, NodeIndex, Type);
            break;
        }
        break;
    }
    case POWRUP:
    {
        Type = *pInfo;
        pStuff = Trig_GetPosition(Pos, NodeIndex);
        pStuff++;
        Uint16 flags = *pStuff++;
        LifeTime = *pStuff;
        NewObject = PowerUp_Create(Type, Pos,
            flags == 0 ? PFLAG_DROPONCREATION : 0, LifeTime, ZeroVector);
        if (*Trig_GetLinksPointer(NodeIndex) != 0)
            ((CPowerUp *)NewObject)->SetNode(NodeIndex);
        NotSuspendedAtStart = 1;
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
            if (NewObject == BaddyList)
                ppList = &BaddyList;
            if (NewObject == EnvironmentalObjectList)
                ppList = &EnvironmentalObjectList;
            if (NewObject == PowerUpList)
                ppList = &PowerUpList;
            NewObject->Suspend(ppList);
        }
        return NewObject;
    }
    return 0;
}

/**
 * Deliver a trigger pulse to one node. Object and power-up nodes create their
 * object, command points count the pulse and run their command list,
 * triggered lights are created, and trick objects are darkened; other nodes
 * ignore it.
 *
 * @param NodeIndex  Index of the trigger node receiving the pulse.
 */
void Trig_SendPulseToNode(Sint32 NodeIndex)
{
    Sint16 *pNode = OffsetList[NodeIndex];

    switch (*pNode)
    {
        SCommandPoint *pCommandPoint;

    case BADDY:
    case POWRUP:
    case SEEDABLEBADDY:
        Trig_CreateObject(NodeIndex);
        break;
    case COMMANDPOINT:
        pCommandPoint = GetCommandPoint(NodeIndex);
        pCommandPoint->PulsesReceived++;
        ExecuteCommandList(pCommandPoint->pCommands, NodeIndex, 0);
        break;
    case OFFLIGHT:
    {
        CVector Pos;

        // Clip distance, inner and fringe radii, amplitude, then the two colors.
        Uint16 *pStuff = Trig_GetPosition(Pos, NodeIndex);
        UseCacheForBits = 0;
        new CLight(
            Pos, NodeIndex,
            pStuff[0], pStuff[1], pStuff[2], pStuff[3],
            pStuff[4], pStuff[5], pStuff[6],
            pStuff[7], pStuff[8], pStuff[9]);
        UseCacheForBits = 1;
        break;
    }
    case TRICKOB:
    case GOALOB:
        TrickOb_DarkenNode(NodeIndex);
        break;
    case RAILPOINT:
    case RAILDEF:
        // Rails ignore pulses.
        break;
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
            case QUIETLY:
                pList->Die();
                break;
            case LOUDLY:
                pList->Hit(pList->mHealth, ZeroVector, 0);
                break;
            }
        }
    }
}

/**
 * Show or hide every object linked from a trigger node. Linked power-ups and
 * environment items have the bits that hide them in a view cleared or set; in
 * a two-player game with a current player only the bit for that player's view
 * changes. Linked lights are switched on when shown, but switched off only in
 * a one-player game.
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
        if (pCurrentPlayer == MechList)
            SetFlags = ITEMFLAGS_INACTIVE2;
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

        switch (*pVisNode)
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
                            if (GNumberOfPlayers == 1)
                                pLight->SwitchOff();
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
            if (pItem != 0)
                pItem->Flags = (pItem->Flags & ClearFlags) | SetFlags;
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
            CBit *pBit;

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
            for (pBit = NonRenderedBitList; pBit != 0; pBit = pBit->mNext)
            {
                if (pBit->mType == BITTYPE_LIGHT && pBit->mLifetime == KillNode)
                {
                    pBit->Die();
                    break;
                }
            }
            break;

        case RAILPOINT:
        case RAILDEF:
            Rail_KillRail(KillNode);
            break;

        // Trick objects stay as they are.
        case TRICKOB:
        case GOALOB:
            break;
        }
    }
}

/**
 * Set the INPUT_SIGNAL flag on every body in a list that belongs to a trigger node.
 *
 * @param pBody  Head of the body list to scan.
 * @param NodeIndex  Trigger node whose bodies receive the signal.
 */
void SendSignalToNode(CBody *pBody, Sint32 NodeIndex)
{
    for (; pBody != 0; pBody = (CBody *)pBody->mNextItem)
    {
        if (pBody->mNode == NodeIndex)
            pBody->mInputFlags |= CBody::INPUT_SIGNAL;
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
        if (pList->mNode == NodeIndex)
            pList->Suspend(ppList);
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
        if (pList->mNode == NodeIndex)
            pList->UnSuspend();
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
    case ENDCOMMANDLIST:
        return 0;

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
        pCommand++;
        break;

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
    case SETSKYCOLOR:
        pCommand += 2;
        break;

    case SETFOGGINGPARAMS:
        pCommand += 3;
        break;

    // Commands followed by a name.
    case 0x73:
    case 0x77:
    case SPOOLIN:
    case SPOOLOUT:
    case SPOOLENV:
    case SETRESTART:
    case SETOBJFILE:
    case SETRESTARTNOMESSAGE:
    case SETRESTART2:
        pCommand = SkipString((char *)pCommand);
        break;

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
    case 0xAF:
        break;

    case ENDIF:
    default:
        return pCommand;
    }

    return pCommand;
}

/**
 * Allocate the dual buffer that a trigger command asks for. The game no longer
 * uses one, so this does nothing and pPSXDualBuffer stays null.
 *
 * @param Size  Size of the buffer in bytes; not read.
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
            Sint32 OldRestart;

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
            OldRestart = RestartNode;
            Trig_SetRestart(GGame == GAME_HORSE ? HorseRestarts[GHorseRestart]
                                       : (char *)pCommands);
            pCommands = SkipString((char *)pCommands);
            if (OldRestart == NO_NODE)
                break;
            if (RestartNode == OldRestart)
                break;
            if (Command != SETRESTARTNOMESSAGE)
            {
                Mess_DeleteAll();
            }
            Front_SaveGameState();
            break;

        case SETRESTART2:
            if (GNumberOfPlayers == 2)
            {
                Trig_SetRestart(GGame == GAME_HORSE ? HorseRestarts[GHorseRestart]
                                           : (char *)pCommands);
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

        case SPOOLLOCK:
            Spool_Sync();
            break;

        case SPOOLMIDI:
            SFX_SpoolInMIDI((char *)pCommands);
            pCommands = SkipString((char *)pCommands);
            break;

        case SETOBJFILE:
            // The file that the level's objects get their models from.
            pCurrentObjFile = (char *)pCommands;
            pCommands = SkipString((char *)pCommands);
            CurrentObjFileRegion = Spool_FindRegion(pCurrentObjFile);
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

        case 0x8A:
            pCommands++;
            break;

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
                Utils_SetVisibilityInBox(min, max, on, in);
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

        case BACKGROUNDON:
            Backgrnd_On(*pCommands++);
            break;

        case BACKGROUNDOFF:
            Backgrnd_Off(*pCommands++);
            break;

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
            if (GVInfo1.VideoMode != VIDEO_PLAYBACK)
            {
                for (Sint32 i = 0; i < pCurrentPlayer->mGaps; i++)
                {
                    if (pCurrentPlayer->mGapChecksum[i] != 0
                        && pCurrentPlayer->mGapChecksum[i] == pCommandPoint->Checksum)
                    {
                        pCurrentPlayer->mGapChecksum[i] = 0;
                        if (pCurrentPlayer->mInBail == 0)
                        {
                            SGapTrick *pGapTrick = GapTricks;
                            while (pGapTrick->Type != SGapTrick::EndOfGaps &&
                                   pGapTrick->Type != pCurrentPlayer->mGapType[i])
                            {
                                pGapTrick++;
                            }

                            if (pGapTrick->Type != SGapTrick::EndOfGaps)
                            {
                                if (pGapTrick->Type < SGapTrick::FirstGivenOnRail)
                                {
                                    pCurrentPlayer->Trick_Trick(
                                        pGapTrick->Name, -pGapTrick->Score, SpinOpen);
                                    SFX_PlayX(SND_GAP, NormalSoundVolume, 0);
                                }
                                else
                                {
                                    pCurrentPlayer->mpGrindGapTrick = pGapTrick;
                                }
                            }
                        }
                    }
                }

                if (Checksum != 0)
                {
                    if (pCurrentPlayer->mGaps < CBruce::MAXGAP)
                    {
                        pCurrentPlayer->mGapChecksum[pCurrentPlayer->mGaps] = Checksum;
                        pCurrentPlayer->mGapType[pCurrentPlayer->mGaps] = GapType;
                        pCurrentPlayer->mGaps++;
                    }
                    else
                    {
                        // No room for another gap: say which ones are waiting.
                        for (i = 0; i < CBruce::MAXGAP; i++)
                        {
                            printf("Checksum %lx, type %d\n",
                                   pCurrentPlayer->mGapChecksum[i],
                                   pCurrentPlayer->mGapType[i]);
                        }
                    }
                }
            }
            break;
        }

        case PLAYSOUND:
            SFX_PlayX((Sint16)*pCommands++, NormalSoundVolume, 0);
            break;

        case STOPSOUND:
            SFX_Stop((Sint16)*pCommands++);
            break;

        case MIDICHANNELMUTE:
            SFX_MIDIChannelMute(*pCommands++);
            break;

        case MIDIFADEIN:
            SFX_MIDIFadeIn(*pCommands++);
            break;

        case MIDIFADEOUT:
            SFX_MIDIFadeOut(*pCommands++);
            break;

        case SETREVERBTYPE:
            SFX_SetReverbType(*pCommands++);
            break;

        case ENDLEVEL:
            Game_Over();
            break;

        case IGNOREBRUCEINPUT:
            // Nothing reads the time that this and the next command set. By mistake,
            // it is taken for a command when there is no skater.
            if (SKATER_FIRST != 0)
                SKATER_FIRST->SetIgnoreInputTimer(*pCommands++);
            break;

        case IGNOREBRUCEINPUTFREEZE:
            if (SKATER_FIRST != 0)
                SKATER_FIRST->SetIgnoreInputFreezeTimer(*pCommands++);
            break;

        case KILLBRUCE:
        {
            // Put a skater who left the level back at the first linked node.
            CVector StartPos; // Not used.
            CVector BestStartPos;
            CSVector *pBestAngles = (CSVector *)Trig_GetPosition(
                BestStartPos, Trig_GetLinksPointer(Node)[1]);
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
            pBruce->mStickToRail = 0;
            pBruce->mAngles = *pBestAngles;
            FudgeAngles(pBruce);
            pBruce->mOldPos = pBruce->mPos;
            pBruce->mSafePos = pBruce->mPos;
            pBruce->mInBail = 0;
            pBruce->mpCamera->ResetOrientation();
            pBruce->CSuper::RunAnim(0, 0, CSuper::END, CSuper::NO_TURN_BACK);
            pBruce->mPanelData.OutOfBounds();
            break;
        }

        case IFPULSECOUNT:
            // Go on only at this pulse, otherwise after the end-if.
            if (pCommandPoint->PulsesReceived == *pCommands++)
                break;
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
                    if (pCommandPoint->NumPulses != INFINITE)
                        pCommandPoint->NumPulses--;
                }
            }
            else
            {
                Trig_SendPulse(Trig_GetLinksPointer(Node));
            }
            break;

        case SENDACTIVATE:
        case SENDSUSPEND:
            SendSuspendOrActivate(Trig_GetLinksPointer(Node), Command);
            break;

        case SENDSIGNAL:
            SendSignalToLinks(Trig_GetLinksPointer(Node));
            break;

        case SENDVISIBLE:
            SendVisibleFromNode(Node, *pCommands);
            pCommands++;
            break;

        case SENDKILL:
            SendKillFromNode(Node, QUIETLY);
            break;

        case SENDKILLLOUDLY:
            SendKillFromNode(Node, LOUDLY);
            break;

        case 0x77:
        case 0xA2:
            pCommands = SkipString((char *)pCommands);
            break;

        case SETSUSPENDDISTANCE:
            SuspendDistance = *pCommands++;
            break;

        case SETOTPUSHBACK:
            M3d_OTPushback = *pCommands++;
            break;

        case SETOTPUSHBACK2:
            M3d_OTPushback2 = *pCommands++;
            break;

        case SETCAMFOCUSEQUALSTRIPOD:
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->LookAtTripod();
            break;

        case SETCAMZOOM:
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetZoom(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;

        case SETCAMPITCHDAMP:
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetPitchDamper(*pCommands);
            pCommands++;
            break;

        case SETCAMYDAMP:
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetTripodPosYDamper(*pCommands);
            pCommands++;
            break;

        case SETCAMANGLE:
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetCamAngle(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;

        case SETCAMDISTXZ:
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetCamXZDistance(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;

        case SETCAMDISTY:
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetCamYDistance(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;

        case SETCAMOFFSETX:
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetCamXOffset(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;

        case SETCAMOFFSETY:
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetCamYOffset(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;

        case SETCAMOFFSETZ:
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetCamZOffset(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;

        case SETCAMCOLIJSIDE:
            // 0 stops the camera from looking for walls beside it.
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetCollisionRayLR((Sint16)*pCommands);
            pCommands++;
            break;

        case SETCAMCOLIJBACK:
            // The camera keeps this, but does not use it.
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetCollisionRayBack((Sint16)*pCommands);
            pCommands++;
            break;

        case SETCAMCOLIJANGLESIDE:
            // How far the camera turns away from a wall beside it.
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetCollisionAngLR(*pCommands);
            pCommands++;
            break;

        case SETCAMCOLIJANGLEBACK:
            // The camera keeps this, but does not use it.
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetCollisionAngBack(*pCommands);
            pCommands++;
            break;

        case SETCAMMODE:
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetMode((ECameraMode)*pCommands);
            pCommands++;
            break;

        case SETCAMCOMPLEXMODE:
            if (CAMERA_FIRST != 0)
                CAMERA_FIRST->SetComplexMode(*pCommands);
            pCommands++;
            break;

        case SETGAMELEVEL:
            CurrentGameLevel = *pCommands++;
            break;

        case ALLOWXA:
            Redbook_XAAllow(true);
            break;

        case DISALLOWXA:
            Redbook_XAAllow(false);
            break;

        case 0x8B:
        case 0xAE:
            pCommands += 2;
            break;

        default:
            break;
        }
    }

    if (NewFoggingParameters != 0)
    {
        M3dInit_SetFoggingParams(ZHither, ZDpqMin, Range);
    }
}

/**
 * List the names of the level's restarts for the cheat menu, and those that
 * begin with 'H' for a game of Horse, and run the level's start-up command
 * nodes. A two-player game runs the command lists of the two-player start nodes;
 * when there are none, or in a one-player game, those of the ordinary start
 * nodes run instead. These command lists wait for any spooling they start.
 */
void Trig_InitialParseTRGFile(void)
{
    NumCheatRestarts = 0;
    for (Sint32 i = 0; i < NumNodes; i++)
    {
        Sint16 *pNode = OffsetList[i];
        if (*pNode == RESTART)
        {
            CVector Dummy;
            char *pNodeName = (char *)Trig_GetPosition(Dummy, i);
            pNodeName += sizeof(CSVector);
            CheatRestarts[NumCheatRestarts++] = pNodeName;
        }
    }

    NumHorseRestarts = 0;
    for (Sint32 i = 0; i < NumNodes; i++)
    {
        Sint16 *pNode = OffsetList[i];
        if (*pNode == RESTART)
        {
            CVector Dummy;
            char *pNodeName = (char *)Trig_GetPosition(Dummy, i);
            pNodeName += sizeof(CSVector);
            if (*pNodeName == 'H')
                HorseRestarts[NumHorseRestarts++] = pNodeName;
        }
    }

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
            if (*pNode == AUTOEXEC)
                ExecuteCommandList((Uint16 *)(pNode + 1), i, 1);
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
            if (GetFlag(CREATEDATSTART, (Uint8 *)(pNode + ObjectNodeLinks + 1 + pNode[ObjectNodeLinks])))
                Trig_CreateObject(i);
            break;
        case POWRUP:
        {
            CVector Pos;
            if (*Trig_GetPosition(Pos, i) == PowerUpAtStart)
                Trig_CreateObject(i);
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
            new CLight(
                Pos, i,
                pStuff[0], pStuff[1], pStuff[2], pStuff[3],
                pStuff[4], pStuff[5], pStuff[6],
                pStuff[7], pStuff[8], pStuff[9]);
            UseCacheForBits = 1;
            break;
        }
        case TRICKOB:
        case GOALOB:
            new CTrickOb(i, 0);
            break;
        case CAMPT:
            CamPt_New(i);
            break;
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

/** Regions of the files with the models of the level, items and medals. */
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
    case BADDY:
        return pNode + ObjectNodeLinks;
    case POWRUP:
        return pNode + PowerUpNodeLinks;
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
    case CAMERAPATH:
        return pNode + NodeLinks;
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

    switch (*pNode)
    {
        Uint8 *pFlags;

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
