// LOCALTXT.cpp -- The texts of the loading screens, the skaters' biographies and what is said on leaving a level.

#include "LOCALTXT.h"
#include "LOADINGSCREEN.h"
#include "TRICKTIPS.h"

/** Loading screen text of the park editor. */
char *pLevelEditorPlayText[] = {
    "- Park Editor -",
    " ",
    "Layout Tips:",
    "- Press start to access the menu.",
    "- Use select to change the camera view.",
    "- L1 and L2 change between sets of",
    "  pieces, R1 and R2 change between",
    "  the pieces in that set.",
    "",
};

/** Loading screen text of trying out an edited park. */
char *pLoadingTestPlayText[] = {
    "- Test Play -",
    " ",
    "Layout Tips:",
    "- Use risers to raise the floor, then",
    "  place other pieces on top of them.",
    "- Link two objects with the gap tool",
    "  to add a gap bonus to your level.",
    "",
};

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
    {ANYTIME_TIP, 2, "HOLD JUMP",
      "LONGER TO", "OLLIE HIGHER"},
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
    {START_TIP, 2, "BUY STATS",
      "TO INCREASE", "YOUR SKILLS"},
    {START_TIP, 2, "HOLD UP TO",
      "ROLL OVER", "HUMPS, RAMPS"},
    {START_TIP, 1, "TAP NOLLIE",
      "THEN X TO", "NOLLIE"},
    {START_TIP, 2, "DOUBLE TAP",
      "UP THEN X", "TO BONELESS"},
    {START_TIP, 2, "USE SWITCH",
      "TRICKS FOR", "HIGHER SCORES"},
    {START_TIP, 2, "OLLIE INTO WALL",
      "AND HIT GRIND", "TO WALLRIDE"},
    {START_TIP, 2, "HOLD GRIND",
      "AND DIRECTION", "FOR LIP TRICKS"},
    {START_TIP, 1, "USE SHOULDER",
      "BUTTONS TO", "SPIN FASTER"},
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
    "spotlight, he's",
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
    "champ in the 80's, he",
    "made the transition",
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

/** Biography of Kareem Campbell. */
char *CampbellBio[] = {
    "Born in New York",
    "and raised in L.A.,",
    "Kareem's smooth",
    "metropolitan style",
    "is recognized on",
    "both coasts. When",
    "not skating, Kareem's",
    "probably overseeing",
    "one of his several",
    "skate companies or",
    "chilling with his",
    "son, li'l Reem.",
    "Kareem's advice",
    "for skaters: 'Do it",
    "for yourself and",
    "keep it honest.'",
    0,
};

/** Biography of Rune Glifberg. */
char *GlifbergBio[] = {
    "When Rune was 11",
    "years old, a friend",
    "brought a skateboard",
    "to his home in",
    "Copenhagen, Denmark.",
    "Later, a skateboard",
    "brought Rune to his",
    "new home in",
    "Huntington Beach,",
    "CA. Here you'll find",
    "the all-terrain",
    "terrorist sessioning",
    "anything he can find:",
    "pools, streets, or",
    "massive vert ramps.",
    0,
};

/** Biography of Eric Koston. */
char *KostonBio[] = {
    "Perhaps the smoothest",
    "street pro there is,",
    "Koston makes",
    "difficult switch",
    "and nollie tricks",
    "look like simple",
    "child's play.",
    "Koston can imitate",
    "other riders' styles",
    "or tricks, or simply",
    "transition into the",
    "grind that bears his",
    "name - the K-grind.",
    0,
};

/** Biography of Bucky Lasek. */
char *LasekBio[] = {
    "Hardened on the",
    "East Coast and",
    "currently refining",
    "his skills in",
    "Carlsbad, CA, Bucky",
    "is equal parts",
    "power, originality",
    "and style. When",
    "Bucky's not dropping",
    "jaws at the local",
    "Mission Valley Skate",
    "Park, you'll find him",
    "loving life with his",
    "wife and daughter.",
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
    "few of the patents",
    "on Rodney's",
    "exhaustive resume.",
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

/** Biography of Andrew Reynolds. */
char *ReynoldsBio[] = {
    "Andrew's only been",
    "a pro since 1996,",
    "but what he may",
    "lack in years, he",
    "makes up for in",
    "control and pure",
    "guts. If you're in",
    "Los Angeles, and",
    "you see somebody",
    "going huge over",
    "a massive stair set",
    "with effortless style,",
    "odds are you're in",
    "the presence of",
    "Turtle Boy himself.",
    0,
};

/** Biography of Geoff Rowley. */
char *RowleyBio[] = {
    "Called the one-man",
    "English invasion,",
    "Geoff Rowley went",
    "from the streets",
    "of Liverpool",
    "to the top of",
    "the skating world.",
    "Currently living in",
    "Huntington Beach,",
    "CA., a few run-ins",
    "with the law haven't",
    "dampened his passion",
    "for long handrails",
    "and huge staircases.",
    0,
};

/** Biography of Elissa Steamer. */
char *SteamerBio[] = {
    "Originally from",
    "Ft. Myers, FL,",
    "Elissa has dominated",
    "nearly every all-girl",
    "event she's entered.",
    "Breaking down all",
    "barriers, she",
    "became the first",
    "female skater to",
    "have a pro model",
    "deck. Now living",
    "in L.A., Elissa",
    "skates like you",
    "wish you could.",
    0,
};

/** Biography of Jamie Thomas. */
char *ThomasBio[] = {
    "Originally from",
    "Alabama, Jamie",
    "has conquered some",
    "of the biggest gaps",
    "and longest rails",
    "ever seen -  his",
    "video parts in",
    "Welcome to Hell",
    "and Misled Youth",
    "prove it.",
    "Jamie is also the",
    "only person to",
    "walk away from the",
    "infamous Leap of",
    "Faith with both",
    "legs intact.",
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

/** Biography of Officer Dick. */
char *Secret1Bio[] = {
    "As a youth, poor",
    "Richard Ennvee",
    "was deemed a ",
    "'Poser' by other",
    "skaters. Distraught",
    "and overtaken by",
    "the need for",
    "revenge, Dick vowed",
    "to some day become",
    "what those skaters",
    "feared most. . . the",
    "long arm of the law!",
    0,
};

/** Biography of Private Carrera. */
char *Secret2Bio[] = {
    "Originally from",
    "Roswell, NM, army",
    "brat Private Carrera",
    "is ready for action.",
    "If it's hard. . .",
    "like skateboarding. . .",
    "she's on it! Creator",
    "of such classic skate",
    "moves as the",
    "Ho Ho-Ho and",
    "Somi Spin, Carrera",
    "is always ready",
    "for some stiff",
    "competition.",
    0,
};

/** Biography of Spider-Man. */
char *SpiderManBio[] = {
    "Given fantastic",
    "powers after being",
    "bitten by a",
    "radioactive spider,",
    "Peter Parker",
    "skates and fights",
    "crime as the",
    "Amazing Spider-Man.",
    "Spider-Man's super",
    "strength, enhanced",
    "reflexes, wall",
    "crawling and web",
    "slinging make him",
    "one of the most",
    "spectacular",
    "skateboarders around.",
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
    "Who built that?!",
    "Serve, set, spike!",
    "Shish kabob?",
    "Don't build this at home!",
    0,
};

/** What is said to a skater who leaves Marseille. */
char *MarseilleOutOfBoundsText[] = {
    "Oooooh...hole!",
    "Pretty clever!",
    "Where am I?",
    "Hmmmm...",
    "Hole in one!",
    0,
};

/** What is said to a skater who leaves Venice Beach. */
char *VeniceOutOfBoundsText[] = {
    "Sand Trap!",
    "Litter Box Dive!",
    "Sand in yer shoes!",
    "Beach Comber!",
    "Eek! Sand Crabs!",
    "Sand . . . wich!",
    0,
};

/** What is said to a skater who leaves Philadelphia. */
char *PhillyOutOfBoundsText[] = {
    "All wet",
    "You big drip!",
    "WATER...BAAAD!",
    "No swimming",
    "Drain it first",
    "I'm drowning!",
    "You're hosed!",
    "Pro Swimmer",
    0,
};

/** What is said to a skater who leaves NY City. */
char *NewYorkOutOfBoundsText[] = {
    "Beat it, kid!",
    "Stay out!",
    "Freeze!",
    "Oops",
    "Duuuuhhhh!",
    "Nice",
    "Good one",
    0,
};

/** What is said to a skater who leaves The Bullring. */
char *BullRingOutOfBoundsText[] = {
    "No way hombre!",
    "Use the cabeza",
    "Ay caramba!",
    "Skate THE RAMP amigo!",
    0,
};

/** What is said to a skater who leaves Skate Heaven. */
char *SkateHeavenOutOfBoundsText[] = {
    "Long way down!",
    "Don't look down!",
    "Learning t'fly?",
    "T'hell in a handbasket!",
    "Nuthin down here bro!",
    0,
};
