// TRIG.cpp -- Level triggers: TRG file loading and parsing, command points,
// restart points and command-list execution
// Object: TRIG.CPP, text 0x80045704-0x80048330

#include "globals.h"
#include "CITEM.h"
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
#include "TOTALCOMMANDPOINTMEMORY.h"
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
#include "CNONRENDEREDBIT.h"
#include "CLIGHT.h"
#include "CPOWERUP.h"
#include "CCAR.h"
#include "TRICKOB.h"
#include "CPANELDATA.h"
#include "CBRUCE.h"
#include "TRIG.h"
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

// Restart and trigger-menu name tables populated while parsing TRG files.
#include "RESTARTNAMETABLES.h"
#include "MEM.h"
#include "FILEIO.h"
#include "CVECTOROPS.h"

// ExecuteCommandList external functions
#include "FRONT.h"
#include <STDIO.H>
#include "DB.h"

/**
 * A command point: the command list run when a skater touches an environment
 * model, linked into its checksum's hash chain and the command-point list.
 */
struct SCommandPoint {
    unsigned short *pCommands;
    unsigned char Collision;
    unsigned char Executed;
    unsigned char NumPulsesSet;
    unsigned char PulsesReceived;
    unsigned short NumPulses;
    unsigned short NodeIndex;
    unsigned int Checksum;
    struct SCommandPoint *pNextSimilar;
    struct SCommandPoint *pNext;
};

/** Node identifiers in the compiled trigger stream. */
enum TriggerNodeType {
    ObjectNode = 1,
    PowerUpNode = 5,
    CommandPointNode = 6,
    SeedableObjectNode = 7,
    RestartTriggerNode = 8,
    CameraPointNode = 13,
    LightNode = 500,
    TriggeredLightNode = 501
};

/** Serialized size of a background checksum followed by angular velocity. */
static const int BackgroundCommandPayloadSize =
    sizeof(Uint32) + sizeof(CSVector);

/** Serialized size of a gap checksum followed by the gap type. */
static const int GapCommandPayloadSize = sizeof(Uint32) + sizeof(Uint16);

/** Gap definitions and score/name metadata used by trigger command 0xC9. */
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

char *CheatRestarts[20] = {0};
char *HorseRestarts[20] = {0};
char *MenuFilenamePointers[40] = {0};

// Trigger-file state and restart counters initialized before parsing.
int NumCheatRestarts = 0;
int NumHorseRestarts = 0;
unsigned short *TrigFile = 0;
int RestartNode = 0xFFFF;
short **OffsetList = 0;
int NumNodes = 0;
char *pCurrentObjFile = 0;
int NumTrigMenuEntries = 0;
static SCommandPoint *CommandPoints = 0;
int TotalCommandPointMemory = 0;

// Globals
// Command points hashed by the low byte of their checksum.
static SCommandPoint *HashTable[256];

// Externals

// Prototypes
static void ExecuteCommandList(
    unsigned short *pCommands, int Node, int WaitForSpooling);
// Functions

/**
 * Empty the trigger menu: clear all 40 MenuFilenamePointers slots and reset
 * NumTrigMenuEntries.
 *
 * Address:   0x80045704
 * Trig_ClearTrigMenu(void)
 */
void Trig_ClearTrigMenu(void)
{
    int i = 0;
    char **pFilename = MenuFilenamePointers;
    do
    {
        *pFilename = 0;
        i++;
        pFilename++;
    } while (i < 40);
    NumTrigMenuEntries = 0;
}

/**
 * Allocate a command point and push it onto both the CommandPoints list and
 * the HashTable bucket chosen by the low byte of its checksum. Collision,
 * executed and pulse state all start cleared.
 *
 * Address:   0x80045730
 * CreateCommandPoint(unsigned int, unsigned short, unsigned short *)
 *
 * @param checksum  Checksum of the environment model whose collision fires the point.
 * @param node  Index of the trigger node that owns the point.
 * @param pCommands  Command list run when the point fires.
 */
static void CreateCommandPoint(unsigned int checksum, unsigned short node, unsigned short *pCommands)
{
    SCommandPoint *pNewCommandPoint =
        (SCommandPoint *)Mem_New(sizeof(SCommandPoint), 0, 1);

    pNewCommandPoint->pNext = CommandPoints;
    CommandPoints = pNewCommandPoint;
    TotalCommandPointMemory += sizeof(SCommandPoint) + sizeof(unsigned int);
    pNewCommandPoint->pNextSimilar = HashTable[checksum & 0xFF];
    HashTable[checksum & 0xFF] = pNewCommandPoint;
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
 *
 * Address:   0x800457D0
 * Trig_DeleteCommandPoints(void)
 */
void Trig_DeleteCommandPoints(void)
{
    int i = 0;
    SCommandPoint **pHash = HashTable;
    do
    {
        *pHash = 0;
        i++;
        pHash++;
    } while (i < 256);

    SCommandPoint *pCP = CommandPoints;
    while (pCP != 0)
    {
        SCommandPoint *pNext = pCP->pNext;
        Mem_Delete(pCP);
        TotalCommandPointMemory -=
            sizeof(SCommandPoint) + sizeof(unsigned int);
        pCP = pNext;
    }
    CommandPoints = 0;
}

/**
 * Return the live command-point entry for a trigger node.  Validates that
 * OffsetList[Node] is a command-point record (type 6), then walks the live
 * CommandPoints chain and returns the entry whose NodeIndex matches Node.
 * Returns 0 if the node is invalid or no live command point exists.
 *
 * Address:   0x80045844
 * GetCommandPoint(int)
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return Matching live command point, or null when the node is invalid.
 */
static SCommandPoint *GetCommandPoint(int Node)
{
    if (Node != 0xFFFF)
    {
        if (*OffsetList[Node] == 6)
        {
            SCommandPoint *pCP = CommandPoints;
            while (pCP != 0)
            {
                if (pCP->NodeIndex == Node)
                    return pCP;
                pCP = pCP->pNext;
            }
        }
    }
    return 0;
}

/**
 * Clear selected collision bits on all command points.
 *
 * Address:   0x800458B8
 * Trig_ResetCPCollisionFlags(int)
 *
 * @param Player  Player-bit mask to clear.
 */
void Trig_ResetCPCollisionFlags(int Player)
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
 * Address:   0x800458F0
 * Trig_ResetCPExecutedFlags(int)
 *
 * @param Player  Player-bit mask whose completed state may be cleared.
 */
void Trig_ResetCPExecutedFlags(int Player)
{
    SCommandPoint *pCP = CommandPoints;
    while (pCP != 0)
    {
        Uint8 executed = pCP->Executed;
        if (executed & Player)
        {
            Uint8 collision = pCP->Collision;
            if (!(collision & Player))
            {
                pCP->Executed = executed & ~Player;
            }
        }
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
 * Address:   0x80045944
 * Trig_TriggerCommandPoint(unsigned int, bool)
 *
 * @param checksum  Checksum of the collided environment model.
 * @param assert  Missing-trigger assertion request; not read.
 * @return Triggered command point, or null when no eligible point is found.
 */
SCommandPoint *Trig_TriggerCommandPoint(unsigned int checksum, bool assert)
{
    SCommandPoint *pSearch = HashTable[checksum & 0xFF];
    SCommandPoint *result = 0;
    while (pSearch != 0)
    {
        if (pSearch->Checksum != checksum)
            goto next;
        {
            Uint8 collision = pSearch->Collision;
            Uint8 executed = pSearch->Executed;
            int Player = pCurrentPlayer->mIndex + 1;
            collision = collision | Player;
            pSearch->Collision = collision;
            if ((executed & Player) != 0)
                goto next;
            {
                unsigned short *pCommands = pSearch->pCommands;
                unsigned short nodeIdx = pSearch->NodeIndex;
                ExecuteCommandList(pCommands, nodeIdx, 0);
                Uint8 exec2 = pSearch->Executed;
                result = pSearch;
                exec2 = exec2 | Player;
                pSearch->Executed = exec2;
                return result;
            }
        }
    next:
        pSearch = pSearch->pNextSimilar;
        result = 0;
    }
    return result;
}

/**
 * Set RestartNode to the first restart node (type 8) whose name matches,
 * ignoring case, or to 0xFFFF when none does.
 *
 * Address:   0x800459FC
 * Trig_SetRestart(char *)
 *
 * @param pName  Name of the restart point.
 */
void Trig_SetRestart(char *pName)
{
    int i = 0;
    RestartNode = 0xFFFF;
    if (NumNodes > 0)
    {
        do
        {
            short *pNode = OffsetList[i];
            if (*pNode == RestartTriggerNode)
            {
                CVector Dummy;
                if (Utils_CompareStrings(
                        reinterpret_cast<char *>(Trig_GetPosition(Dummy, i))
                            + sizeof(CSVector), pName, ~0u))
                {
                    RestartNode = i;
                    return;
                }
            }
            i++;
        } while (i < NumNodes);
    }
}

/**
 * Turn a skater half a turn, level it, and rebuild its rotation matrix, front
 * and up vectors from the new heading.
 *
 * Address:   0x80045AA8
 * FudgeAngles(CBruce *)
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
        (pBruce->mAngles.vy + 0x800) &
        0xFFF;
    Temp1.vx = -0x1000;
    Temp1.vy = 0;
    Temp1.vz = 0;
    Utils_RotateY(Temp2, Temp1,
                  pBruce->mAngles.vy);
    pBruce->mRotationMatrix.m[0][0] = Temp2.vx;
    pBruce->mRotationMatrix.m[1][0] = Temp2.vy;
    pBruce->mRotationMatrix.m[2][0] = Temp2.vz;
    Temp1.vx = 0;
    Temp1.vy = 0;
    Temp1.vz = -0x1000;
    Utils_RotateY(Temp2, Temp1,
                  pBruce->mAngles.vy);
    pBruce->mFront.vx = pBruce->mRotationMatrix.m[0][2] = Temp2.vx;
    pBruce->mFront.vy = pBruce->mRotationMatrix.m[1][2] = Temp2.vy;
    pBruce->mFront.vz = pBruce->mRotationMatrix.m[2][2] = Temp2.vz;
    pBruce->mUp.vx = pBruce->mRotationMatrix.m[0][1] = 0;
    pBruce->mUp.vy = pBruce->mRotationMatrix.m[1][1] = -0x1000;
    pBruce->mUp.vz = pBruce->mRotationMatrix.m[2][1] = 0;
}

/**
 * Move every skater to the selected restart node and run its command list.  In
 * a two-player game (other than GGame 7) the first skater is then moved 100
 * units forward, or to the "RE_2P" restart point when the level has one.
 *
 * Address:   0x80045B9C
 * Trig_ExecuteRestart(void)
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
        MechListCopy = (CBody *)MechListCopy->mNextItem;
    }

    // Skip name string after position data
    char *pName = (char *)(pAngles + 1);
    if (*pName != 0)
    {
        do
        {
            pName++;
        } while (*pName != 0);
    }
    pName++;
    unsigned short *cmds = (unsigned short *)(pName + ((int)pName & 1));
    ExecuteCommandList(cmds, RestartNode, 1);

    if (GNumberOfPlayers != 2)
        return;
    if (GGame == 7)
        return;

    // Rotation + position update
    CBruce *pMan = (CBruce *)MechList;
    CVector Dummy = pMan->mFront * 100;
    pMan->mPos += Dummy;

    if (NumNodes <= 0)
        return;
    int i = 0;
    do
    {
        short *pNode = OffsetList[i];
        if (*pNode == RestartTriggerNode &&
            Utils_CompareStrings(
                reinterpret_cast<char *>(Trig_GetPosition(Dummy, i))
                    + sizeof(CSVector), "RE_2P", ~0u))
        {
            CVector StartPos;
            unsigned short *restartAngles = Trig_GetPosition(StartPos, i);
            pMan->mPos = StartPos;
            pMan->mOldPos = StartPos;
            pMan->mAngles = *(CSVector *)restartAngles;
            FudgeAngles(pMan);
        }
        i++;
    } while (i < NumNodes);
}

/**
 * Free the loaded trigger file and forget the cheat and horse restart names
 * that pointed into it.
 *
 * Address:   0x80045DA8
 * Trig_DeleteTrigFile(void)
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
 * turning each node offset into an address. When the last node is an 0xFF
 * end marker the allocation is shrunk to end just past it, and the kept size
 * is stored in TrigFileSize.
 *
 * Address:   0x80045DD8
 * Trig_LoadTRG(char *)
 *
 * @param Name  Base filename loaded with the `.trg` extension.
 */
void Trig_LoadTRG(char *Name)
{
    char *p = ".trg";
    char Buf[30];
    char *pFrom = Name;
    char *pTo = Buf;
    Uint8 ch = *pFrom;
    if (ch != 0)
    {
        do
        {
            pFrom++;
            *pTo = ch;
            ch = *pFrom;
            pTo++;
        } while (ch != 0);
    }
    Uint8 ech = *p;
    if (ech != 0)
    {
        do
        {
            p++;
            *pTo = ech;
            ech = *p;
            pTo++;
        } while (ech != 0);
    }
    *pTo = 0;
    TrigFile = (Uint16 *)Mem_New(FileIO_Open(Buf), 0, 1);
    FileIO_Load(TrigFile);
    FileIO_Sync();

    unsigned int *pTRG = (unsigned int *)TrigFile;
    unsigned short n = *((unsigned short *)pTRG + 4);
    pTRG += 3;
    OffsetList = (short **)pTRG;
    NumNodes = n;
    int i = 0;
    if (n != 0)
    {
        do
        {
            int val = *pTRG;
            int base = (int)TrigFile;
            i++;
            *pTRG = val + base;
            pTRG++;
        } while (i < NumNodes);
    }
    char *pStart = (char *)OffsetList[NumNodes - 1];
    if (*(short *)pStart == 0xFF)
    {
        int newsize = pStart - (char *)TrigFile;
        newsize = (newsize + 5) & -4;
        Mem_Shrink(TrigFile, newsize);
        TrigFileSize = newsize;
    }

}

/** Trig_FakeTRG diagnostic messages. */
static char TrigFakeTRGMessage1[] = "Trig_FakeTRG 1\n";
static char TrigFakeTRGMessage2[] = "Trig_FakeTRG 2\n";

/** Scratch allocation used while commands wait for asynchronous spooling. */
static unsigned int *pPSXDualBuffer = 0;

/** Command list given to environment-item nodes: pulse the links, then end. */
static unsigned short CrateCommands[2] = {
    3, 0xFFFF
};

/** Regions of the object, items and medals files. */
unsigned char CurrentObjFileRegion = 0;
unsigned char CurrentItemsFileRegion = 0;
unsigned char CurrentMedalsFileRegion = 0;

int TrigFileSize;

/**
 * Search a trigger node's 0xFF-terminated flag list for a flag identifier.
 *
 * Address:   0x80045F0C
 * GetFlag(unsigned char, unsigned char *)
 *
 * @param flag  Flag identifier to search for.
 * @param pFlags  First byte of the flag list.
 * @return 1 when the identifier is present; otherwise 0.
 */
unsigned char GetFlag(unsigned char flag, unsigned char *pFlags)
{
    while (*pFlags != 0xFF)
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
 * Step past a trigger node's 0xFF-terminated flag list.
 *
 * Address:   0x80045F44
 * SkipFlags(unsigned char *)
 *
 * @param pFlags  First byte of the flag list.
 * @return First byte following the 0xFF flag-list terminator.
 */
char *SkipFlags(unsigned char *pFlags)
{
    while (*pFlags != 0xFF)
        pFlags++;
    return (char *)(pFlags + 1);
}

/** TRG data after variable-length lists starts on a 32-bit word boundary. */
template <class T>
static inline T *Trig_WordAligned(void *cursor)
{
    const Uint32 mask = sizeof(Uint32) - 1;
    const Uint32 address = reinterpret_cast<Uint32>(cursor);
    return reinterpret_cast<T *>((address + mask) & ~mask);
}

/**
 * Create a scripted actor, platform, traffic car or power-up from a node.
 * A seedable node uses the ordinary object layout and sets the seedable bit.
 * Objects start suspended unless marked active. A node can also disable
 * distance-based suspension and let its script control the body.
 *
 * Address:   0x80045F74
 * Trig_CreateObject(int)
 *
 * @param NodeIndex  Index of the trigger node to build from.
 * @return Newly created body, or null for unsupported or failed creation.
 */
CBody *Trig_CreateObject(int NodeIndex)
{
    enum { StartActive = 2, ManualSuspension = 4 };

    int ManualSuspendControl = 0;
    int Seedable = 0;
    CBody *NewObject = 0;
    short *pInfo = OffsetList[NodeIndex];
    int NodeType = *pInfo++;
    int NotSuspendedAtStart;
    int Type;
    CVector Pos;
    unsigned short *pStuff;
    int LifeTime;

    switch (NodeType)
    {
    case SeedableObjectNode:
        Seedable = 1;
        // Fall through. The two object nodes have the same layout.
    case ObjectNode:
    {
        Type = *pInfo;
        pInfo += 2;
        short linkCount = *pInfo;
        pInfo += linkCount + 1;
        Uint8 *flags = reinterpret_cast<Uint8 *>(pInfo);
        NotSuspendedAtStart = GetFlag(StartActive, flags);
        ManualSuspendControl = GetFlag(ManualSuspension, flags);

        pInfo = Trig_WordAligned<short>(SkipFlags(flags));

        switch (Type)
        {
        case ScriptOnlyObjectType:
            NewObject = new CScriptOnlyBaddy(pInfo, NodeIndex);
            break;
        case PlatformObjectType:
            NewObject = new CPlatform(pInfo, NodeIndex);
            break;
        case CAR_TYPE_TAXI:
        case CAR_TYPE_POLICE:
        case CAR_TYPE_VAN:
        case CAR_TYPE_CABLE:
        case CAR_TYPE_KART:
        case CAR_TYPE_MAR:
            NewObject = new CCar(pInfo, NodeIndex, Type);
            break;
        }
        break;
    }
    case PowerUpNode:
    {
        Type = *pInfo;
        pStuff = Trig_GetPosition(Pos, NodeIndex);
        pStuff++;
        unsigned int flags = *pStuff++;
        LifeTime = *pStuff;
        CPowerUp *powerUp = PowerUp_Create(Type, Pos,
            flags == 0 ? PowerUpDropToGround : 0, LifeTime, ZeroVector);
        NewObject = powerUp;
        if (*Trig_GetLinksPointer(NodeIndex) != 0)
            powerUp->SetNode(NodeIndex);
        NotSuspendedAtStart = 1;
        break;
    }
    }

    if (NewObject != 0)
    {
        NewObject->mNode = NodeIndex;
        if (ManualSuspendControl != 0)
        {
            NewObject->mCBodyFlags &= ~CBody::SuspendByDistance;
        }
        if (Seedable != 0)
        {
            NewObject->mCBodyFlags |= CBody::SeedableBody;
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
 * Deliver a trigger pulse to one node. Object and power-up nodes (types 1, 5
 * and 7) create their object, command-point nodes (type 6) count the pulse
 * and run their command list, light nodes (0x1F5) create their CLight, and
 * trick-object nodes (0xC and 0xE) are darkened; other node types ignore it.
 *
 * Address:   0x8004622C
 * Trig_SendPulseToNode(int)
 *
 * @param NodeIndex  Index of the trigger node receiving the pulse.
 */
void Trig_SendPulseToNode(int NodeIndex)
{
    short *pNode = OffsetList[NodeIndex];
    CVector Pos;

    switch (*pNode)
    {
    case ObjectNode:
    case PowerUpNode:
    case SeedableObjectNode:
        Trig_CreateObject(NodeIndex);
        break;
    case CommandPointNode:
    {
        SCommandPoint *pCommandPoint = GetCommandPoint(NodeIndex);
        unsigned short *pCommands = pCommandPoint->pCommands;
        pCommandPoint->PulsesReceived++;
        ExecuteCommandList(pCommands, NodeIndex, 0);
        break;
    }
    case TriggeredLightNode:
    {
        /* Clip distance, inner and fringe radii, amplitude, then the two
         * RGB colours. */
        unsigned short *pStuff = Trig_GetPosition(Pos, NodeIndex);
        UseCacheForBits = 0;
        new CLight(
            Pos, NodeIndex,
            pStuff[0], pStuff[1], pStuff[2], pStuff[3],
            pStuff[4], pStuff[5], pStuff[6],
            pStuff[7], pStuff[8], pStuff[9]);
        UseCacheForBits = 1;
        break;
    }
    case 12:
    case 14:
        TrickOb_DarkenNode(NodeIndex);
        break;
    case 10:
    case 11:
        // Rail nodes ignore pulses.
        break;
    }
}

/**
 * Send a pulse to each trigger node in a link list.
 *
 * Address:   0x800463E8
 * Trig_SendPulse(unsigned short *)
 *
 * @param pLinkInfo  Link list: a count followed by that many node indices.
 */
void Trig_SendPulse(unsigned short *pLinkInfo)
{
    unsigned short *pLink = pLinkInfo + 1;
    unsigned short NumLinks = *pLinkInfo;
    int i = 0;

    if (NumLinks != 0)
    {
        do
        {
            i = i + 1;
            Trig_SendPulseToNode(*pLink);
            pLink++;
        } while (i < NumLinks);
    }
}

/**
 * Walk a body list and invoke the selected virtual kill path for
 * every body associated with the requested node.
 *
 * Address:   0x80046444
 * KillInList(int, CBody *, int)
 *
 * @param Node  Index of the trigger node whose bodies are killed.
 * @param pList  First body in the list.
 * @param How  Zero invokes `Die`; one applies a full-health `Hit` with no knockback.
 */
static void KillInList(int Node, CBody *pList, int How)
{
    CBody *body = pList;
    if (body == 0)
        return;
    do
    {
        if (body->mNode == Node)
        {
            switch (How)
            {
            case 0:
                body->Die();
                break;
            case 1:
                body->Hit(
                    body->mHealth,
                    ZeroVector,
                    0);
                break;
            }
        }
        body = (CBody *)body->mNextItem;
    } while (body != 0);
}

/**
 * Show or hide every object linked from a trigger node. Linked power-ups
 * (type 5) and environment items (types 2, 9, 12 and 14) have their per-view
 * hide bits (0x01 and 0x40) cleared or set; in a two-player game with a
 * current player only the bit for that player's view changes. Linked lights
 * (0x1F5) are switched on when shown, but switched off only in a one-player
 * game.
 *
 * Address:   0x80046504
 * SendVisibleFromNode(int, int)
 *
 * @param node  Index of the trigger node whose links are affected.
 * @param visible  Nonzero to show linked objects; zero to hide them.
 */
static void SendVisibleFromNode(int node, int visible)
{
    int SetFlags;
    int ClearFlags;
    unsigned short *pNodes;
    unsigned short NumLinks;

    // Determine visibility mask based on player
    CBruce *pPlayer = pCurrentPlayer;
    if (pPlayer == 0 || GNumberOfPlayers == 1)
    {
        SetFlags = M3dItem_HiddenInBothViews;
    }
    else
    {
        SetFlags = M3dItem_HiddenInView1;
        if (pPlayer == MechList)
            SetFlags = M3dItem_HiddenInView2;
    }
    ClearFlags = ~SetFlags;
    if (visible != 0)
        SetFlags = 0;
    else
        ClearFlags = -1;

    {
        int i;

        pNodes = Trig_GetLinksPointer(node);
        NumLinks = *pNodes;
        pNodes++;

        for (i = 0; i < NumLinks; i++)
        {
            unsigned short VisNode = *pNodes;
            short *pVisNode = OffsetList[VisNode];
            pNodes++;

            switch (*pVisNode)
            {
                CPowerUp *pUp;
                CBit *pBit;

            case 5:
                // PowerUp — iterate PowerUpList, match on node.
                pUp = (CPowerUp *)PowerUpList;
                for (; pUp != 0;
                     pUp = (CPowerUp *)pUp->mNextItem)
                {
                    if (pUp->mNode == VisNode)
                    {
                        unsigned short flags = pUp->mFlags;
                        pUp->mFlags =
                            (flags & ClearFlags) | SetFlags;
                        break;
                    }
                }
                break;

            case TriggeredLightNode:
                // NonRenderedBitList.
                pBit = NonRenderedBitList;
                for (; pBit != 0; pBit = pBit->mNext)
                {
                    if (pBit->mType == 2 && pBit->mLifetime == VisNode)
                    {
                        if (visible != 0)
                            ((CLight *)pBit)->mOn = 1;
                        else if (GNumberOfPlayers == 1)
                            ((CLight *)pBit)->mOn = 0;
                        break;
                    }
                }
                break;

            case 2:
            case 9:
            case 14:
            case 12:
                pVisNode++;
                pVisNode += *pVisNode + 1;
                if ((int)pVisNode & 2)
                    pVisNode++;
                {
                    Item *pItem = Spool_FindEnviroItem(*(int *)pVisNode);
                    if (pItem != 0)
                    {
                        unsigned short flags = pItem->Flags;
                        pItem->Flags = (flags & ClearFlags) | SetFlags;
                    }
                }
                break;
            }
        }
    }
}

/**
 * Kill every object linked from a trigger node. For an object node (type 1),
 * environmental platforms on that node flagged 0x100 with specific flag 0x10
 * are marked 0x20 and, unless they have specific flag 0x20, send their death
 * pulse and bounce off the current player; if none bounced, the node's bodies
 * in the baddy and environmental-object lists are killed with KillInList.
 * Linked environment items (types 2 and 9) are hit or hidden in both views,
 * rails (types 10 and 11) are removed, and lights (0x1F4, 0x1F5) die.
 *
 * Address:   0x8004675C
 * SendKillFromNode(int, int)
 *
 * @param Node  Index of the trigger node whose links are killed.
 * @param How  Kill mode: zero destroys linked objects; one applies hit behavior.
 */
static void SendKillFromNode(int Node, int How)
{
    unsigned short *pNodes = Trig_GetLinksPointer(Node);
    unsigned short NumLinks = *pNodes;
    pNodes++;
    int Bounced;

    {
        for (int i = 0; i < NumLinks; i++)
        {
            unsigned short KillNode;
            short *pKillNode;
            CBody *pList;

            KillNode = *pNodes++;
            pKillNode = OffsetList[KillNode];
            Bounced = 0;

            switch (*pKillNode)
            {
            case 1:
                goto body_kill;
            case 2:
            case 9:
                goto enviro_kill;
            case 10:
            case 11:
                goto rail_kill;
            case 12:
            case 14:
                goto next_link;
            case LightNode:
            case TriggeredLightNode:
                goto bit_kill;
            default:
                goto next_link;
            }

        body_kill:
        {
            // Kill in EnvironmentalObjectList
            pList = EnvironmentalObjectList;
            if (pList == 0)
                goto after_enviro;
            do
            {
                CPlatform *pPlatform = (CPlatform *)pList;
                unsigned short bodyNode = pList->mNode;
                if (bodyNode != KillNode)
                    goto next_body;
                {
                    unsigned short status = pList->mFlags;
                    if (!(status & 0x100))
                        goto next_body;
                    int flags2 = pPlatform->mSpecificFlags;
                    if (!(flags2 & 0x10))
                        goto next_body;
                    pList->mFlags = status | 0x20;
                    if (flags2 & 0x20)
                        goto next_body;
                    // Kill: send pulse, set kill flag, call Bounce
                    unsigned short bn = pList->mNode;
                    Trig_SendPulse(Trig_GetLinksPointer(bn));
                    pPlatform->mDeathPulseSent = 1;
                    pPlatform->Bounce(
                        pCurrentPlayer,
                        pCurrentPlayer->mVel);
                }
                Bounced = 1;
            next_body:
                pList = (CBody *)pList->mNextItem;
            } while (pList != 0);
        after_enviro:
            if (Bounced != 0)
                goto next_link;
            KillInList(KillNode, BaddyList, How);
            KillInList(KillNode, EnvironmentalObjectList, How);
        }
        goto next_link;

    enviro_kill:
        {
            Item *pItem;

            pKillNode++;
            pKillNode += *pKillNode + 1;
            if ((int)pKillNode & 2)
                pKillNode++;
            pItem = Spool_FindEnviroItem(*(int *)pKillNode);
            if (pItem == 0)
                goto next_link;
            if (How == 1)
            {
                Exp_HitEnvItem(pItem, 0, 0xFFFF);
                goto next_link;
            }
            pItem->Flags |= M3dItem_HiddenInBothViews;
            goto next_link;
        }

    bit_kill:
        {
            CBit *pBit = NonRenderedBitList;
            if (pBit == 0)
                goto next_link;
            do
            {
                if (pBit->mType == 2 && pBit->mLifetime == KillNode)
                {
                    pBit->Die();
                    goto next_link;
                }
                pBit = pBit->mNext;
            } while (pBit != 0);
            goto next_link;
        }

    rail_kill:
        Rail_KillRail(KillNode);

    next_link:
        ;
        }
    }
}

/**
 * Set input flag 1 on every body in a list that belongs to a trigger node.
 *
 * Address:   0x80046A08
 * SendSignalToNode(CBody *, int)
 *
 * @param pBody  Head of the body list to scan.
 * @param NodeIndex  Trigger node whose bodies receive the signal.
 */
void SendSignalToNode(CBody *pBody, int NodeIndex)
{
    while (pBody != 0)
    {
        if (pBody->mNode == NodeIndex)
        {
            pBody->mInputFlags |= 1;
        }
        pBody = (CBody *)pBody->mNextItem;
    }
}

/**
 * Signal the bodies of every object node (types 1 and 7) in a link list,
 * searching both the baddy and environmental-object lists.
 *
 * Address:   0x80046A48
 * SendSignalToLinks(unsigned short *)
 *
 * @param pLinkInfo  Link list: a count followed by that many node indices.
 */
void SendSignalToLinks(unsigned short *pLinkInfo)
{
    unsigned short *pLink = pLinkInfo + 1;
    unsigned short NumLinks = *pLinkInfo;
    int i = 0;
    if (NumLinks != 0)
    {
        do
        {
            int NodeIndex = *pLink;
            short *pNode = OffsetList[NodeIndex];
            if (*pNode == 1 || *pNode == 7)
            {
                SendSignalToNode(BaddyList, NodeIndex);
                SendSignalToNode(EnvironmentalObjectList, NodeIndex);
            }
            i++;
            pLink++;
        } while (i < NumLinks);
    }
}

/**
 * Suspend every body in a list that belongs to a trigger node.
 *
 * Address:   0x80046B08
 * SendSuspend(CBody **, int)
 *
 * @param ppList  Address of the body-list head to scan and update.
 * @param NodeIndex  Trigger node whose bodies are suspended.
 */
void SendSuspend(CBody **ppList, int NodeIndex)
{
    CBody *pList = *ppList;
    while (pList != 0)
    {
        if (pList->mNode == NodeIndex)
        {
            pList->Suspend(ppList);
        }
        pList = (CBody *)pList->mNextItem;
    }
}

/**
 * Return every suspended body that belongs to a trigger node to the list it
 * was suspended from.
 *
 * Address:   0x80046B70
 * SendUnSuspend(int)
 *
 * @param NodeIndex  Trigger node whose bodies are reactivated.
 */
void SendUnSuspend(int NodeIndex)
{
    CBody *pList = SuspendedList;
    while (pList != 0)
    {
        if (pList->mNode == NodeIndex)
        {
            pList->UnSuspend();
        }
        pList = (CBody *)pList->mNextItem;
    }
}

/**
 * Suspend or reactivate the bodies of every object node (types 1 and 7) in a
 * link list.
 *
 * Address:   0x80046BCC
 * SendSuspendOrActivate(unsigned short *, int)
 *
 * @param pLinkInfo  Link list: a count followed by that many node indices.
 * @param signaltype  Signal 5 suspends linked bodies; other values resume them.
 */
void SendSuspendOrActivate(unsigned short *pLinkInfo, int signaltype)
{
    unsigned short *pLink = pLinkInfo + 1;
    int i = 0;
    unsigned short NumLinks = *pLinkInfo;
    if (NumLinks != 0)
    {
        do
        {
            int NodeIndex = *pLink;
            short *pNode = OffsetList[NodeIndex];
            if (*pNode == 1 || *pNode == 7)
            {
                if (signaltype == 5)
                {
                    SendSuspend(&BaddyList, NodeIndex);
                    SendSuspend(&EnvironmentalObjectList, NodeIndex);
                }
                else
                {
                    SendUnSuspend(NodeIndex);
                }
            }
            i++;
            pLink++;
        } while (i < NumLinks);
    }
}

/**
 * Step past a NUL-terminated string embedded in trigger data, rounding up to
 * the next 16-bit word.
 *
 * Address:   0x80046CBC
 * SkipString(char *)
 *
 * @param pText  First character of the string.
 * @return Halfword-aligned pointer immediately after the terminated string.
 */
unsigned short *SkipString(char *pText)
{
    if (*pText != 0)
    {
        do
        {
            pText++;
        } while (*pText != 0);
    }
    pText++;
    return (unsigned short *)(pText + ((int)pText & 1));
}

/**
 * Step over one command in a trigger command list, including whatever
 * inline data that command carries.
 *
 * Address:   0x80046CF4
 * SkipCommand(unsigned short *)
 *
 * @param pCommand  Command word to skip.
 * @return Pointer to the next command, or null for the end marker.
 */
static unsigned short *SkipCommand(unsigned short *pCommand)
{
    switch (*pCommand++)
    {
    case 0xFFFF:
        return 0;

    case 0x82:
    case 0x87:
    case 0x8B:
    case 0x8F:
    case 0x90:
    case 0x91:
    case 0x92:
    case 0xA7:
    case 0xAE:
    case 0xC8:
    case 0xCA:
        pCommand += 2;
        break;

    case 0x68:
        pCommand += 3;
        break;

    case 0x73:
    case 0x77:
    case 0x7E:
    case 0x7F:
    case 0x80:
    case 0x8C:
    case 0x8E:
    case 0xB0:
    case 0xB2:
        pCommand = SkipString((char *)pCommand);
        break;

    case 2:
    {
        if (*(Uint8 *)pCommand != 0)
        {
            do
            {
                pCommand = SkipString((char *)pCommand);
            } while (*(Uint8 *)pCommand != 0);
        }
        pCommand++;
        break;
    }

    case 0xAB:
    {
        unsigned int *p_checksum =
            (unsigned int *)(((int)pCommand + 3) & ~3);
        pCommand = (unsigned short *)
            ((char *)p_checksum + BackgroundCommandPayloadSize);
        break;
    }

    case 0xC9:
    {
        unsigned int *p_checksum =
            (unsigned int *)(((int)pCommand + 3) & ~3);
        pCommand = (unsigned short *)
            ((char *)p_checksum + GapCommandPayloadSize);
        break;
    }

    case 0x8D:
        pCommand += 2;
        // Fall through: both formats end in the same aligned entry list.
    case 0x85:
    {
        int *p_pos;
        while (*pCommand != 0xFF)
        {
            p_pos = (int *)((int)pCommand + 3);
            p_pos = (int *)((int)p_pos & ~3);
            // Skip the box bounds, stored as two XYZ vectors.
            p_pos += 2 * sizeof(CVector) / sizeof(*p_pos);
            pCommand = (unsigned short *)p_pos;
        }
        pCommand++;
        break;
    }

    case 0x8A:
    case 0x0D:
    case 0x69:
    case 0x6A:
    case 0x83:
    case 0x84:
    case 0x86:
    case 0x93:
    case 0x94:
    case 0x99:
    case 0x9A:
    case 0x9B:
    case 0x9C:
    case 0xA0:
    case 0xA3:
    case 0xA4:
    case 0xA5:
    case 0xA6:
    case 0xA8:
    case 0xA9:
    case 0xAA:
    case 0xAC:
    case 0xB1:
        pCommand++;
        break;

    // Commands without inline payload data already point at the next command.
    case 3:
    case 4:
    case 5:
    case 0x0A:
    case 0x0B:
    case 0x0C:
    case 0x66:
    case 0x67:
    case 0x79:
    case 0x7A:
    case 0x81:
    case 0x88:
    case 0x89:
    case 0xAD:
    case 0xAF:
        break;

    // End-if already points at the following command.
    case 0x95:
    default:
        return pCommand;
    }

    return pCommand;
}

/**
 * Allocate the dual buffer requested by trigger command 0x97; not implemented,
 * so this does nothing and pPSXDualBuffer is left unset.
 *
 * Address:   0x8004701C
 * Trig_AllocateDualBuffer(unsigned int)
 *
 * @param Size Requested scratch-buffer size; not read.
 */
void Trig_AllocateDualBuffer(unsigned int Size)
{
}

/**
 * Free the dual buffer, if one is allocated, and clear pPSXDualBuffer.
 *
 * Address:   0x80047024
 * Trig_RemoveDualBuffer(void)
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
 * Interprets one node's trigger-command stream, dispatching gameplay,
 * presentation, audio, camera, and level-state operations until its end marker.
 *
 * Address:   0x8004704C
 * ExecuteCommandList(unsigned short *, int, int)
 *
 * @param pCommands  First command of the list.
 * @param Node  Index of the trigger node that owns the list, in OffsetList.
 * @param WaitForSpooling  Nonzero to block after commands that begin asset spooling.
 */
static void ExecuteCommandList(unsigned short *pCommands, int Node, int WaitForSpooling)
{
    int NewFoggingParameters = 0;
    int ZHither, ZDpqMin;
    unsigned int Range;
    SCommandPoint *pCommandPoint = GetCommandPoint(Node);

    /* Trace messages for the fake-TRG diagnostics; not used. */
    static const char fakeTrgEnter[] =
        "\nEnter Trig_FakeTRG\n";
    static const char fakeTrgExit[] =
        "Exit Trig_FakeTRG\n";

    while (*pCommands != 0xFFFF)
    {
        unsigned short Command = *pCommands;
        pCommands++;
        if ((unsigned int)(Command - 2) >= 0xC9)
        {
            goto next_cmd;
        }

        switch (Command)
        {
        case 0x02:
        {
            // Define cheat restart strings
            NumCheatRestarts = 0;
            if (*(unsigned char *)pCommands == 0)
                goto case_02_done;
            do
            {
                CheatRestarts[NumCheatRestarts++] = (char *)pCommands;
                pCommands = SkipString((char *)pCommands);
            } while (*(unsigned char *)pCommands != 0);
        case_02_done:
            pCommands++;
            break;
        }

        case 0x97:
        {
            // Allocate dual buffer
            Trig_RemoveDualBuffer();
            unsigned short val = *pCommands;
            pCommands++;
            unsigned int size = ((((val << 5) - val) << 2) + val) << 3;
            Trig_AllocateDualBuffer(size);
            break;
        }

        case 0x8C:
        case 0xB0:
        {
            // Set restart
            int OldRestart = RestartNode;
            Trig_SetRestart(GGame == 7 ? HorseRestarts[GHorseRestart]
                                       : (char *)pCommands);
            pCommands = SkipString((char *)pCommands);
            if (OldRestart == 0xFFFF)
                break;
            if (RestartNode == OldRestart)
                break;
            if (Command != 0xB0)
            {
                Mess_DeleteAll();
            }
            Front_SaveGameState();
            break;
        }

        case 0xB2:
        {
            // Set restart (2-player only)
            if (GNumberOfPlayers == 2)
            {
                Trig_SetRestart(GGame == 7 ? HorseRestarts[GHorseRestart]
                                           : (char *)pCommands);
            }
            goto skip_string;
        }

        case 0x7E:
            Spool_PSX((char *)pCommands, 0, 0, 1);
            if (WaitForSpooling)
            {
                Spool_Sync();
            }
            pCommands = SkipString((char *)pCommands);
            break;

        case 0x7F:
        {
            // Spool clear PSX
            Spool_ClearPSX((char *)pCommands);
            pCommands = SkipString((char *)pCommands);
            break;
        }

        case 0x80:
            Spool_PSX((char *)pCommands, 1, 0, 1);
            if (WaitForSpooling)
            {
                Spool_Sync();
            }
            pCommands = SkipString((char *)pCommands);
            break;

        case 0x81:
        {
            // Spool sync
            Spool_Sync();
            break;
        }

        case 0x9F:
        {
            // SFX spool MIDI
            SFX_SpoolInMIDI((char *)pCommands);
            goto skip_string;
        }

        case 0x8E:
        {
            // Store obj file + find region
            pCurrentObjFile = (char *)pCommands;
            pCommands = SkipString((char *)pCommands);
            CurrentObjFileRegion = Spool_FindRegion(pCurrentObjFile);
            break;
        }

        case 0x85:
        {
            CVector min, max;
            while (*pCommands != 0xFF)
            {
                int *p_pos = (int *)(((int)pCommands + 3) & ~3);
                min.vx = *p_pos++ << 12;
                min.vy = *p_pos++ << 12;
                min.vz = *p_pos++ << 12;
                max.vx = *p_pos++ << 12;
                max.vy = *p_pos++ << 12;
                max.vz = *p_pos++ << 12;
                Utils_KillEverythingInBox(min, max);
                pCommands = (unsigned short *)p_pos;
            }
            pCommands++;
            break;
        }

        case 0x8A:
            pCommands++;
            break;

        case 0x8D:
        {
            // Set visibility in box loop
            unsigned short on = *pCommands++;
            unsigned short in = *pCommands++;
            CVector min, max;
            while (*pCommands != 0xFF)
            {
                int *p_pos = (int *)(((int)pCommands + 3) & ~3);
                min.vx = *p_pos++ << 12;
                min.vy = *p_pos++ << 12;
                min.vz = *p_pos++ << 12;
                max.vx = *p_pos++ << 12;
                max.vy = *p_pos++ << 12;
                max.vz = *p_pos++ << 12;
                Utils_SetVisibilityInBox(min, max, on, in);
                pCommands = (unsigned short *)p_pos;
            }
            pCommands++;
            break;
        }

        case 0xAB:
        {
            // Create background
            unsigned int *p_checksum =
                (unsigned int *)(((int)pCommands + 3) & ~3);
            unsigned int checksum = *p_checksum++;
            pCommands = (unsigned short *)p_checksum;
            CSVector ang_vel;
            ang_vel.vx = *pCommands++;
            ang_vel.vy = *pCommands++;
            ang_vel.vz = *pCommands++;
            CBackground *pBackground =
                new CBackground(checksum, ang_vel);
            if (pBackground == 0)
                break;
            break;
        }

        case 0x83:
        {
            // Backgrnd_On
            Backgrnd_On(*pCommands);
            pCommands++;
            break;
        }

        case 0x84:
        {
            // Backgrnd_Off
            Backgrnd_Off(*pCommands);
            pCommands++;
            break;
        }

        case 0x68:
        {
            // Set fog params (deferred)
            ZHither = *pCommands++;
            NewFoggingParameters = 1;
            ZDpqMin = *pCommands++;
            Range = *pCommands++;
            break;
        }

        case 0xC8:
        {
            // Set fade colour
            unsigned int fadecolor = *pCommands++ << 16;
            fadecolor += *pCommands++;
            M3d_FadeColour = fadecolor;
            break;
        }

        case 0xCA:
        {
            // Set sky color + update
            unsigned int skycolor = *pCommands++ << 16;
            skycolor += *pCommands++;
            Db_SkyColor = skycolor;
            Db_UpdateSky();
            break;
        }

        case 0xC9:
        {
            // Gap trick assignment
            unsigned int *pChecksum = (unsigned int *)(((int)pCommands + 3) & ~3);
            unsigned int Checksum = *pChecksum++;
            pCommands = (unsigned short *)pChecksum;
            int GapType = *pCommands++;
            if (GVInfo1.VideoMode == 2)
                break;

            int i;
            for (i = 0; i < pCurrentPlayer->mGaps; i++)
            {
                if (pCurrentPlayer->mGapChecksum[i] != 0)
                {
                    if (pCurrentPlayer->mGapChecksum[i] ==
                        pCommandPoint->Checksum)
                    {
                        pCurrentPlayer->mGapChecksum[i] = 0;
                        if (pCurrentPlayer->mInBail == 0)
                        {
                            SGapTrick *pGapTrick = GapTricks;
                            while (pGapTrick->Type != -1 &&
                                   pGapTrick->Type !=
                                       pCurrentPlayer->mGapType[i])
                            {
                                pGapTrick++;
                            }

                            if (pGapTrick->Type != -1)
                            {
                                if (pGapTrick->Type < 20000)
                                {
                                    pCurrentPlayer->Trick_Trick(
                                        pGapTrick->Name,
                                        -pGapTrick->Score,
                                        0);
                                    SFX_PlayX(161, 0x2000, 0);
                                }
                                else
                                {
                                    pCurrentPlayer->mpGrindGapTrick =
                                        pGapTrick;
                                }
                            }
                        }
                    }
                }
            }

            if (Checksum == 0)
                break;
            if (pCurrentPlayer->mGaps < 10)
            {
                pCurrentPlayer->mGapChecksum[pCurrentPlayer->mGaps] =
                    Checksum;
                pCurrentPlayer->mGapType[pCurrentPlayer->mGaps] = GapType;
                pCurrentPlayer->mGaps++;
            }
            else
            {
                // The ten pending gap slots are full; report their contents.
                i = 0;
                do
                {
                    printf("Checksum %lx, type %d\n",
                           pCurrentPlayer->mGapChecksum[i],
                           pCurrentPlayer->mGapType[i]);
                    i++;
                } while (i < 10);
            }
            break;
        }

        case 0x69:
        {
            // SFX_PlayX
            short sfxId = *pCommands;
            pCommands++;
            SFX_PlayX(sfxId, 0x2000, 0);
            break;
        }

        case 0x6A:
        {
            // SFX_Stop
            short sfxId = *pCommands;
            SFX_Stop(sfxId);
            pCommands++;
            break;
        }

        case 0x96:
        {
            // SFX MIDI channel mute
            SFX_MIDIChannelMute(*pCommands);
            pCommands++;
            break;
        }

        case 0x9B:
        {
            // SFX MIDI fade in
            SFX_MIDIFadeIn(*pCommands);
            pCommands++;
            break;
        }

        case 0x9C:
        {
            // SFX MIDI fade out
            SFX_MIDIFadeOut(*pCommands);
            pCommands++;
            break;
        }

        case 0x9D:
        {
            // SFX set reverb type
            SFX_SetReverbType(*pCommands);
            pCommands++;
            break;
        }

        case 0x9E:
        {
            // Game over
            Game_Over();
            break;
        }

        case 0xA3:
        {
            // Set MechList anim speed
            CBruce *pBruce = (CBruce *)MechList;
            if (pBruce == 0)
                break;
            unsigned short val = *pCommands;
            pCommands++;
            pBruce->mIgnoreBruceInputTimer = val;
            break;
        }

        case 0xB1:
        {
            // Set MechList anim param
            CBruce *pBruce = (CBruce *)MechList;
            if (pBruce == 0)
                break;
            unsigned short val = *pCommands;
            pCommands++;
            pBruce->mIgnoreBruceInputFreezeTimer = val;
            break;
        }

        case 0x98:
        {
            // Teleport player
            CVector StartPos;
            CVector BestStartPos;
            CSVector *pBestAngles = (CSVector *)Trig_GetPosition(
                BestStartPos, Trig_GetLinksPointer(Node)[1]);
            CBruce *pBruce = pCurrentPlayer;
            CBody &body = (*pBruce);
            body.mPos = BestStartPos;
            body.mVel.vx = 0;
            body.mVel.vy = -0x4000;
            body.mVel.vz = 0;
            body.mAcc.vx = 0;
            body.mAcc.vy = 0;
            body.mAcc.vz = 0;
            body.mPos.vy += 0xFFFE7000;
            pBruce->Trick_Bail();
            pBruce->mDoingATrick = 0;
            pBruce->mJumpPending = 0;
            pBruce->mJumpStrength = 0;
            pBruce->ResetTrickBuffers();
            pBruce->mStickToRail = 0;
            // Face the linked node's stored angles.
            body.mAngles = *pBestAngles;
            FudgeAngles(pBruce);
            body.mOldPos = body.mPos;
            // Preserve this position as Bruce's next safe restart point.
            pBruce->mSafePos = body.mPos;
            pBruce->mInBail = 0;
            pBruce->mpCamera->ResetOrientation();
            pBruce->CSuper::RunAnim(0, 0, -1, -1);
            pBruce->mPanelData.OutOfBounds();
            break;
        }

        case 0x94:
        {
            // Conditional: skip to the end-if unless the pulse count equals
            // the value
            if (pCommandPoint->PulsesReceived == *pCommands++)
                break;
            // Check for endif (0x95) or skip commands until 0x95
            if (*pCommands == 0x95)
            {
                pCommands++;
                break;
            }
            do
            {
                pCommands = SkipCommand(pCommands);
            } while (*pCommands != 0x95);
            pCommands++;
            break;
        }

        case 0x86:
        {
            // Set the repeat count, once
            if (pCommandPoint->NumPulsesSet == 0)
            {
                pCommandPoint->NumPulses = *pCommands;
                pCommandPoint->NumPulsesSet = 1;
            }
            pCommands++;
            break;
        }

        case 0x03:
        {
            // Pulse the node's links while its repeat count lasts
            if (pCommandPoint != 0)
            {
                unsigned short repeat = pCommandPoint->NumPulses;
                if (repeat != 0)
                {
                    Trig_SendPulse(Trig_GetLinksPointer(Node));
                    unsigned short rep = pCommandPoint->NumPulses;
                    if (rep != 0xFFFF)
                        pCommandPoint->NumPulses = rep - 1;
                }
            }
            else
            {
                Trig_SendPulse(Trig_GetLinksPointer(Node));
            }
            break;
        }

        case 0x04:
        case 0x05:
        {
            // Send signal to links with param
            SendSuspendOrActivate(Trig_GetLinksPointer(Node), Command);
            break;
        }

        case 0x0A:
        {
            // Send signal to links
            SendSignalToLinks(Trig_GetLinksPointer(Node));
            break;
        }

        case 0x0D:
        {
            // Send visible from node
            SendVisibleFromNode(Node, *pCommands);
            pCommands++;
            break;
        }

        case 0x0B:
        {
            // Send kill from node (0)
            SendKillFromNode(Node, 0);
            break;
        }

        case 0x0C:
        {
            // Send kill from node (1)
            SendKillFromNode(Node, 1);
            break;
        }

        case 0x77:
        case 0xA2:
        skip_string:
            pCommands = SkipString((char *)pCommands);
            break;

        case 0xAA:
        {
            // Set suspend distance
            SuspendDistance = *pCommands++;
            break;
        }

        case 0xA6:
        {
            // Set OT pushback
            M3d_OTPushback = *pCommands++;
            break;
        }

        case 0xA9:
        {
            // Set OT pushback 2
            M3d_OTPushback2 = *pCommands++;
            break;
        }

        case 0xAD:
        {
            // Camera save orient
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera == 0)
                break;
            pCamera->mFocus = pCamera->mTripod;
            break;
        }

        case 0xA7:
        {
            // Camera set zoom
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera == 0)
            {
                pCommands += 2;
                break;
            }
            pCamera->SetZoom(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;
        }

        case 0xA8:
        {
            // Camera heading set
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera != 0)
            {
                int heading = Sint16(*pCommands);
                pCamera->mPitchDamper = heading;
            }
            pCommands++;
            break;
        }

        case 0xAC:
        {
            // Camera pitch set
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera != 0)
            {
                int pitch = Sint16(*pCommands);
                pCamera->mTripodPosYDamper = pitch;
            }
            pCommands++;
            break;
        }

        case 0x82:
        {
            // Camera set angle
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera == 0)
            {
                pCommands += 2;
                break;
            }
            pCamera->SetCamAngle(*pCommands, pCommands[1]);
            pCommands += 2;
            break;
        }

        case 0x87:
        {
            // Camera set XZ distance
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera == 0)
            {
                pCommands += 2;
                break;
            }
            pCamera->SetCamXZDistance(pCommands[0], pCommands[1]);
            pCommands += 2;
            break;
        }

        case 0x8F:
        {
            // Camera set Y distance
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera == 0)
            {
                pCommands += 2;
                break;
            }
            pCamera->SetCamYDistance(*pCommands, pCommands[1]);
            pCommands += 2;
            break;
        }

        case 0x90:
        {
            // Camera set X offset
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera == 0)
            {
                pCommands += 2;
                break;
            }
            pCamera->SetCamXOffset(*pCommands, pCommands[1]);
            pCommands += 2;
            break;
        }

        case 0x91:
        {
            // Camera set Y offset
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera == 0)
            {
                pCommands += 2;
                break;
            }
            pCamera->SetCamYOffset(*pCommands, pCommands[1]);
            pCommands += 2;
            break;
        }

        case 0x92:
        {
            // Camera set Z offset
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera == 0)
            {
                pCommands += 2;
                break;
            }
            pCamera->SetCamZOffset(*pCommands, pCommands[1]);
            pCommands += 2;
            break;
        }

        case 0x99:
        {
            // A zero ray setting disables both side probes.
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera == 0)
            {
                pCommands++;
                break;
            }
            pCamera->SetCollisionRayLR(Sint16(*pCommands));
            pCommands++;
            break;
        }

        case 0x9A:
        {
            // Stored separately from the rear probe enable field.
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera == 0)
            {
                pCommands++;
                break;
            }
            pCamera->SetCollisionRayBack(Sint16(*pCommands));
            pCommands++;
            break;
        }

        case 0xA4:
        {
            // Scale the turn away from a side obstacle.
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera == 0)
            {
                pCommands++;
                break;
            }
            pCamera->SetCollisionAngLR(*pCommands);
            pCommands++;
            break;
        }

        case 0xA5:
        {
            // The demo stores this setting but uses a fixed rear angle.
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera == 0)
            {
                pCommands++;
                break;
            }
            pCamera->SetCollisionAngBack(*pCommands);
            pCommands++;
            break;
        }

        case 0xA0:
        {
            // Camera set look-at flag
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera != 0)
                pCamera->mCameraMode = (ECameraMode)*pCommands;
            pCommands++;
            break;
        }

        case 0xA1:
        {
            // Camera set complex mode
            CCamera *pCamera = (CCamera *)CameraList;
            if (pCamera == 0)
            {
                pCommands++;
                break;
            }
            pCamera->SetComplexMode(*pCommands);
            pCommands++;
            break;
        }

        case 0x93:
        {
            // Set current game level
            CurrentGameLevel = *pCommands++;
            break;
        }

        case 0x88:
        {
            // XA allow on
            Redbook_XAAllow(true);
            break;
        }

        case 0x89:
        {
            // XA allow off
            Redbook_XAAllow(false);
            break;
        }

        case 0x8B:
        case 0xAE:
            pCommands += 2;
            break;

        default:
            break;
        }

    next_cmd:;
    }

    // Post-loop: apply fog if flag was set
    if (NewFoggingParameters != 0)
    {
        M3dInit_SetFoggingParams(ZHither, ZDpqMin, Range);
    }
}

/**
 * Build the restart name tables and run the level's start-up command nodes.
 * Every restart node (type 8) adds its name to CheatRestarts, and names
 * beginning with 'H' also to HorseRestarts; RestartNode is cleared. A
 * two-player game runs the command lists of its type 0xF nodes; when there
 * are none, or in a one-player game, the type 4 nodes run instead. These
 * command lists wait for any spooling they start.
 *
 * Address:   0x80047D3C
 * Trig_InitialParseTRGFile(void)
 */
void Trig_InitialParseTRGFile(void)
{
    NumCheatRestarts = 0;
    int i = 0;
    if (i < NumNodes)
    {
        do
        {
            short *pNode = OffsetList[i];
            CVector Dummy;
            if (*pNode == RestartTriggerNode)
            {
                char *pNodeName = reinterpret_cast<char *>(Trig_GetPosition(Dummy, i));
                pNodeName += sizeof(CSVector);
                CheatRestarts[NumCheatRestarts++] = pNodeName;
            }
            i++;
        } while (i < NumNodes);
    }

    NumHorseRestarts = 0;
    i = 0;
    if (i < NumNodes)
    {
        do
        {
            short *pNode = OffsetList[i];
            CVector Dummy;
            if (*pNode == RestartTriggerNode)
            {
                char *pNodeName = reinterpret_cast<char *>(Trig_GetPosition(Dummy, i));
                pNodeName += sizeof(CSVector);
                if (*pNodeName == 'H')
                    HorseRestarts[NumHorseRestarts++] = pNodeName;
            }
            i++;
        } while (i < NumNodes);
    }

    RestartNode = 0xFFFF;
    int Found = 0;
    if (GNumberOfPlayers == 2)
    {
        i = 0;
        if (i < NumNodes)
        {
            do
            {
                short *pNode = OffsetList[i];
                if (*pNode == 15)
                {
                    Found = 1;
                    ExecuteCommandList((unsigned short *)(pNode + 1), i, 1);
                }
                i++;
            } while (i < NumNodes);
        }
    }

    if (Found == 0)
    {
        i = 0;
        if (i < NumNodes)
        {
            do
            {
                short *pNode = OffsetList[i];
                if (*pNode == 4)
                    ExecuteCommandList((unsigned short *)(pNode + 1), i, 1);
                i++;
            } while (i < NumNodes);
        }
    }
}

/**
 * Create the run-time state for the loaded trigger nodes. Object nodes
 * (type 1) carrying flag 1, and power-up nodes whose first word after the
 * position is 1, create their objects; type 7 nodes are not created here.
 * Command-point nodes (type 6) register their own command list, and
 * environment-item nodes (types 2 and 9) a default list that pulses their
 * links. Trick-object nodes (0xC, 0xE) get a CTrickOb, camera-point nodes
 * (0xD) a camera point and light nodes (0x1F4) a CLight. The trigger menu is
 * then rebuilt from the restart-node names.
 *
 * Address:   0x80047F44
 * Trig_ParseTRGFile(void)
 */
void Trig_ParseTRGFile(void)
{
    for (int i = 0; i < NumNodes; i++)
    {
        short *pNode = OffsetList[i];
        CVector Pos;
        unsigned int checksum;

        switch (*pNode)
        {
        case SeedableObjectNode:
        {
            // This node checks its flag list but waits for a pulse.
            short linkCount = pNode[3];
            GetFlag(1, reinterpret_cast<Uint8 *>(pNode + 4 + linkCount));
            break;
        }
        case ObjectNode:
        {
            short linkCount = pNode[3];
            if (GetFlag(1, reinterpret_cast<Uint8 *>(pNode + 4 + linkCount)))
                Trig_CreateObject(i);
            break;
        }
        case PowerUpNode:
            if (*Trig_GetPosition(Pos, i) == 1)
                Trig_CreateObject(i);
            break;
        case CommandPointNode:
        {
            pNode++; // Past the node type.
            pNode += *pNode + 1; // Skip the link count and links.
            const Uint16 nodeIndex = i;
            if (reinterpret_cast<Uint32>(pNode) & sizeof(Uint16))
                pNode++;
            checksum = *reinterpret_cast<Uint32 *>(pNode);
            CreateCommandPoint(checksum, nodeIndex,
                reinterpret_cast<Uint16 *>(pNode + 2));
            break;
        }
        case 2:
        case 9:
        {
            pNode++; // Past the node type.
            pNode += *pNode + 1; // Skip the link count and links.
            if (reinterpret_cast<Uint32>(pNode) & sizeof(Uint16))
                pNode++;
            checksum = *reinterpret_cast<Uint32 *>(pNode);
            CreateCommandPoint(checksum, i, CrateCommands);
            break;
        }
        case LightNode:
        {
            /* Clip distance, inner and fringe radii, amplitude, then the two
             * RGB colours. */
            unsigned short *pStuff = Trig_GetPosition(Pos, i);
            UseCacheForBits = 0;
            new CLight(
                Pos, i,
                pStuff[0], pStuff[1], pStuff[2], pStuff[3],
                pStuff[4], pStuff[5], pStuff[6],
                pStuff[7], pStuff[8], pStuff[9]);
            UseCacheForBits = 1;
            break;
        }
        case 12:
        case 14:
            new CTrickOb(i, 0);
            break;
        case CameraPointNode:
            CamPt_New(i);
            break;
        }
    }

    // Collect restart names for the trigger menu.
    Trig_ClearTrigMenu();
    for (int i = 0; i < NumNodes; i++)
    {
        short *pNode = OffsetList[i];
        if (*pNode == RestartTriggerNode)
        {
            CVector Dummy;
            char *pNodeName = reinterpret_cast<char *>(Trig_GetPosition(Dummy, i));
            pNodeName += sizeof(CSVector);
            MenuFilenamePointers[NumTrigMenuEntries++] = pNodeName;
        }
    }
}

/**
 * Return the link-list payload pointer for a trigger node.
 *
 * Address:   0x8004827C
 * Trig_GetLinksPointer(int)
 *
 * @param node  Index of the trigger node in OffsetList.
 * @return Pointer to the node's link payload for node types that carry links.
 */
unsigned short *Trig_GetLinksPointer(int node)
{
    unsigned short *pNode = (unsigned short *)OffsetList[node];

    switch (*pNode)
    {
    case ObjectNode:
        return pNode + 3;
    case PowerUpNode:
        return pNode + 2;
    case 2:
    case 3:
    case CommandPointNode:
    case RestartTriggerNode:
    case 9:
    case 10:
    case 11:
    case 12:
    case CameraPointNode:
    case 14:
    case 1000:
    case 1001:
        return pNode + 1;
    }
}

/**
 * Reads a trigger node's three position words (their offset varies by node
 * type), stores each shifted left 12 bits into `pos`, and returns the pointer
 * just past them.  For unrecognized node types `pos` is left unchanged and the
 * returned pointer is undefined.
 *
 * Address:   0x80048330
 * Trig_GetPosition(CVector &, int)
 *
 * @param pos  Receives the node position.
 * @param node  Index of the trigger node in OffsetList.
 * @return Pointer past the position words (angles/data that follow).
 */
unsigned short *Trig_GetPosition(CVector &pos, int node)
{
    unsigned short *pNode;
    unsigned short *pPos;
    int *pLong;

    pNode = (unsigned short *)OffsetList[node];

    switch (*pNode)
    {
        unsigned char *pFlags;

    case ObjectNode:
    case SeedableObjectNode:
        pFlags = (unsigned char *)(pNode + (pNode[3] + 4));
        while (*pFlags != 0xFF)
        {
            pFlags++;
        }
        pLong = Trig_WordAligned<int>(pFlags + 1);
        pos.vx = pLong[0] << 12;
        pos.vy = pLong[1] << 12;
        pos.vz = pLong[2] << 12;
        break;
    case 3:
    case RestartTriggerNode:
    case 10:
    case 11:
    case CameraPointNode:
    case 1000:
    case 1001:
        pPos = pNode + 2 + pNode[1];
        pLong = Trig_WordAligned<int>(pPos);
        pos.vx = pLong[0] << 12;
        pos.vy = pLong[1] << 12;
        pos.vz = pLong[2] << 12;
        break;
    case PowerUpNode:
        pPos = pNode + 3 + pNode[2];
        pLong = Trig_WordAligned<int>(pPos);
        pos.vx = pLong[0] << 12;
        pos.vy = pLong[1] << 12;
        pos.vz = pLong[2] << 12;
        break;
    case LightNode:
    case TriggeredLightNode:
        pLong = Trig_WordAligned<int>(pNode + 1);
        pos.vx = pLong[0] << 12;
        pos.vy = pLong[1] << 12;
        pos.vz = pLong[2] << 12;
        break;
    }
    pPos = (unsigned short *)(pLong + 3);
    return pPos;
}
