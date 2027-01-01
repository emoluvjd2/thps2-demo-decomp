// LOCALTXT.cpp -- The texts of the loading screens, the skaters' biographies and what is said on leaving a level.

#include "LOCALTXT.h"
#include "LOADINGSCREEN.h"
#include "TRICKTIPS.h"

/** Loading screen text of free skate. */
char *pLoadingPracticeText[] = {
    "- Free Skate -",
    " ",
    "Rules:",
    "- No time limit.",
    "- Practice your tricks and lines.",
    "- Look for gaps and secret areas.",
    "",
};

/** Loading screen text of single session. */
char *pLoadingSingleText[] = {
    "- Single Session -",
    " ",
    "Rules:",
    "- Skate your best 2 minute run.",
    "- Mix up your tricks for higher scores.",
    "- Skate switch for additional points.",
    "",
};

/** Loading screen text of trick attack. */
char *pLoadingTrickText[] = {
    "- Trick Attack -",
    " ",
    "Rules:",
    "- A head to head battle for high score.",
    "- Use manuals for big combos.",
    "- Run into your opponent to knock",
    "  him to the ground.",
    "",
};

/** Loading screen text of HORSE. */
char *pLoadingHorseText[] = {
    "- HORSE -",
    " ",
    "Rules:",
    "- You have 10 seconds to make a trick.",
    "- Opponent must match or beat the trick.",
    "- Score lower or bail and get a letter.",
    "- Get all letters first and you lose!",
    "",
};

/** Loading screen text of graffiti. */
char *pLoadingGraffitiText[] = {
    "- Graffiti -",
    " ",
    "Rules:",
    "- Player 1 is blue, Player 2 is red.",
    "- Bust a big trick to tag an obstacle.",
    "- Steal objects back with a better trick.",
    "- Whoever tags the most objects, wins!",
    "",
};

/** Loading screen text of tag. */
char *pLoadingTagText[] = {
    "- Tag -",
    "Rules:",
    "- One player's 'it', the other runs away.",
    "- When 'it', your timer counts down.",
    "- Bust big tricks to slow your opponent.",
    "- A pre-battle decides who's 'it' first.",
    "- If you're 'it' and your time runs out,",
    "  you lose!",
    "",
};

/** Loading screen text of contests. */
char *pLoadingContestText[] = {"Contest", ""};

/** What stands before a tip, and before one the skater needs again. */
char *TEXT_TIP = "TIP: ";
char *TEXT_REMEMBER = "REMEMBER: ";

// clang-format off
/**
 * Trick-tip descriptors and their message lines, in the order of ETrickTip.
 */
const CTrickTipText TRICKTIP[NUM_TIPS + 1] = {
    {START_TIP, 2, "HOLD X TO",
      "CROUCH AND", "GO FASTER"},
    {ANYTIME_TIP, 2, "DONT HOLD FORWARD",
      "UNLESS YOU WANT", "TO LEAVE RAMPS"},
    {ANYTIME_TIP, 2, "HOLD JUMP LONGER",
      "TO OLLIE HIGHER", 0},
    {ANYTIME_TIP, 2, "RELEASE JUMP AT",
      "THE TOP OF RAMPS", "FOR BIG AIR"},
    {ANYTIME_TIP, 2, "HOLD FORWARD TO",
      "GET OVER POOL LIP", 0},
    {BAIL_TIP, 2, "USE LEFT AND",
      "RIGHT TO BALANCE", "WHILE GRINDING"},
    {ANYTIME_TIP, 2, "PRESS JUMP WHILE",
      "GRINDING TO", "OLLIE OUT"},
    {START_TIP, 2, "PRESS X AT",
      "IMPACT TO", "LAND BIG DROPS"},
    {START_TIP, 2, "USE R2 TO",
      "SWITCH OR", "UNSWITCH"},
    {START_TIP, 2, "HIT BUTTONS",
      "TO GET UP", "FASTER"},
    {START_TIP, 2, "TAP UP THEN",
      "DOWN TO", "MANUAL"},
    {START_TIP, 2, "SCORE POINTS",
      "TO FILL YOUR", "SPECIAL BAR"},
    {START_TIP, 2, "TRY SPECIAL",
      "TRICKS WHEN", "POWERED UP"},
    {START_TIP, 2, "EARN MONEY",
      "BY COMPLETING", "LEVEL GOALS"},
    {START_TIP, 2, "SPEND CASH ON",
      "STATS, TRICKS", "AND DECKS"},
    {START_TIP, 2, "HOLD UP TO",
      "ROLL OVER", "HUMPS, RAMPS"},
    {START_TIP, 1, "TAP UP",
      "THEN JUMP", "TO NOLLIE"},
    {START_TIP, 2, "DOUBLE TAP UP",
      "THEN JUMP", "TO BONELESS"},
    {START_TIP, 2, "USE SWITCH",
      "TRICKS FOR", "HIGHER SCORES"},
    {START_TIP, 2, "OLLIE INTO WALL",
      "AND HIT GRIND", "TO WALLRIDE"},
    {START_TIP, 2, "HOLD GRIND",
      "AND DIRECTION", "FOR LIP TRICKS"},
    {START_TIP, 1, "USE R1 AND L1",
      "TO SPIN FASTER", 0},
    {START_TIP, 2, 0, 0, 0},
};
// clang-format on

/** Biography of Tony Hawk. */
char *HawkBio[] = {
    "Possibly the most",
    "influential skate-",
    "boarder of all time,",
    "Tony has invented",
    "hundreds of tricks",
    "including the stale-",
    "fish, madonna, and",
    "720, and is the only",
    "person to land the",
    "vaunted 900.",
    0,
};

/** Biography of Bob Burnquist. */
char *BurnquistBio[] = {
    "At 23, Sao Paulo,",
    "Brazil's Bob Burnquist",
    "has no equal. Since",
    "his first moments in",
    "the professional",
    "spotlight he's",
    "continuously amazed",
    "the world of skating.",
    "His innovative switch-",
    "stance skating and",
    "unmistakable style",
    "combined with a true",
    "passion for every",
    "aspect of the sport",
    "have set him apart. ",
    0,
};

/** Biography of Steve Caballero. */
char *CaballeroBio[] = {
    "Cab has left his mark",
    "on three decades of",
    "skateboarding and is",
    "considered a legend",
    "in the sport. Rising",
    "to the top as a Vert",
    "champion in the 80's,",
    "he made the transition",
    "into an accomplished",
    "street skater in the",
    "90's. Along with",
    "innovating the",
    "Caballerial, a smooth",
    "style and longevity",
    "remain the hallmarks",
    "of his career.",
    0,
};

/** What stands in place of a biography of Kareem Campbell. */
char *CampbellBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What stands in place of a biography of Rune Glifberg. */
char *GlifbergBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What stands in place of a biography of Eric Koston. */
char *KostonBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What stands in place of a biography of Bucky Lasek. */
char *LasekBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** Biography of Rodney Mullen. */
char *MullenBio[] = {
    "The godfather of",
    "technical street",
    "skating, Rodney was",
    "a freestyle world",
    "champ 35 times over",
    "before bringing his",
    "mind-boggling skills",
    "to the street skating",
    "scene in 1990.",
    "The kickflip, kickflip-",
    "underflip, impossible,",
    "360-flip, casper, and",
    "darkslide are just a",
    "few of the patents on",
    "Rodney's exhaustive",
    "resume.",
    0,
};

/** Biography of Chad Muska. */
char *MuskaBio[] = {
    "The Muska's popularity",
    "grows each and every",
    "year, a fact most",
    "recently evidenced",
    "by his choice as",
    "Transworld's Street",
    "Skater of 1999.",
    "Perhaps inspired",
    "by a youth spent",
    "growing up in",
    "Las Vegas, Chad is",
    "constantly pushing",
    "both street skating",
    "and equipment design",
    "in ever more",
    "outrageous directions.",
    0,
};

/** What stands in place of a biography of Andrew Reynolds. */
char *ReynoldsBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What stands in place of a biography of Geoff Rowley. */
char *RowleyBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What stands in place of a biography of Elissa Steamer. */
char *SteamerBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What stands in place of a biography of Jamie Thomas. */
char *ThomasBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What stands in place of a biography for the skaters the player makes. */
char *CustomBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What stands in place of a biography of Officer Dick. */
char *Secret1Bio[] = {
    " ",
    "     Bio Not",
    "     Available",
    "     For",
    "     Secret",
    "     Skater 1",
    0,
};

/** What stands in place of a biography of Private Carrera. */
char *Secret2Bio[] = {
    " ",
    "     Bio Not",
    "     Available",
    "     For",
    "     Secret",
    "     Skater 2",
    0,
};

/** Biography of Spider-Man. */
char *SpiderManBio[] = {
    "Given fantastic",
    "powers after being",
    "bitten by a",
    "radioactive spider,",
    "Peter Parker fights",
    "crime as the",
    "Amazing Spider-Man.",
    "Spider-Man's super",
    "strength, enhanced",
    "reflexes, wall",
    "crawling and web",
    "slinging make him",
    "one of the most",
    "spectacular",
    "superheroes around.",
    0,
};

/** What is said to a skater who leaves a level without lines of its own. */
char *GenericOutOfBoundsText[] = {
    "Out of bounds!",
    "Nice one!",
    "You suck!",
    "Don't do drugs!",
    0,
};

/** What is said to a skater who leaves a park the player made. */
char *CustomParkOutOfBoundsText[] = {
    "You got shafted",
    "Who put that there?",
    "Don't build this at home!",
    "Serve, set, spike!",
    "Shish kabob?",
    0,
};

/** What is said to a skater who leaves Marseille. */
char *MarseilleOutOfBoundsText[] = {
    "Oooooh...hole!",
    "Pretty clever!",
    "Where am I?",
    "Hmmmm...",
    0,
};

/** What is said to a skater who leaves Philadelphia. */
char *PhillyOutOfBoundsText[] = {
    "You're all wet!",
    "You big drip!",
    "Out of the pool!",
    "No swimming",
    "Drain it first",
    "I'm drowning!",
    "You're hosed!",
    "TH ProSwimmer",
    0,
};

/** What is said to a skater who leaves NY City. */
char *NewYorkOutOfBoundsText[] = {
    "Beat it, kid!",
    "Stay outta there!",
    "You can't do that!",
    "Police!  Freeze!",
    "Oops",
    "Duuuuhhhh!",
    "Nice",
    0,
};

/** What is said to a skater who leaves The Bullring. */
char *BullRingOutOfBoundsText[] = {
    "Wrong way hombre!",
    "Usin th' old cabeza",
    "Ai caramba!",
    "Skate THE RAMP amigo!",
    0,
};

/** What is said to a skater who leaves Skate Heaven. */
char *SkateHeavenOutOfBoundsText[] = {
    "T'hell in a handbasket!",
    "Long way down!",
    "Don't look down!",
    "Ya learning t'fly?",
    "Nuthin down here bro!",
    0,
};
