// STATS.cpp -- The skaters with their boards and biographies, the levels with their
// goals, and the light on the skaters.

#include "STATS.h"
#include "CAREER.h"
#include "SCHARACTERPROGRESS.h"
#include "LOCALTXT.h"
#include "SLIGHT.h"
#include <LIBGTE.H>

/**
 * What the vert style adds to and takes from each skill, in the order of EStat: air,
 * hangtime, ollie, speed, spin, landing, switch, rail balance, lip balance, manuals.
 */
static Sint8 VertStatModifiers[NUMSTATS] = {2, 1, -1, 2, 1, -1, 0, -2, 0, -2};

/** What the street style adds to and takes from each skill, in the same order. */
static Sint8 StreetStatModifiers[NUMSTATS] = {-1, -2, 1, 1, -1, 1, 1, 1, -2, 1};

/** The style in between leaves the skills alone. */
static Sint8 AllAroundStatModifiers[NUMSTATS] = {};

Sint8 *StatModifiers[NUM_STYLES] = {VertStatModifiers, StreetStatModifiers, AllAroundStatModifiers};

/** What the skater selection says about Tony Hawk. */
static char *HawkBio[] = {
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

/** What the skater selection says about Chad Muska. */
static char *MuskaBio[] = {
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

/** What the skater selection says about Rodney Mullen. */
static char *MullenBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What the skater selection says about Bob Burnquist. */
static char *BurnquistBio[] = {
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

/** What the skater selection says about Steve Caballero. */
static char *CaballeroBio[] = {
    "Cab has left his mark",
    "on three decades of",
    "skateboarding and is",
    "considered by most a",
    "legend in the sport.",
    "He became a world",
    "Am pool Champ at 14,",
    "rose to the top of the",
    "vert rankings in the",
    "80's, and is an",
    "accomplished street",
    "skater in the 90's.",
    "Style, power and",
    "longevity remain the",
    "hallmarks of his career.",
    0,
};

/** What the skater selection says about Geoff Rowley. */
static char *RowleyBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What the skater selection says about Bucky Lasek. */
static char *LasekBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What the skater selection says about Kareem Campbell. */
static char *CampbellBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What the skater selection says about Andrew Reynolds. */
static char *ReynoldsBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What the skater selection says about Rune Glifberg. */
static char *GlifbergBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What the skater selection says about Jamie Thomas. */
static char *ThomasBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What the skater selection says about Elissa Steamer. */
static char *SteamerBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What the skater selection says about Eric Koston. */
static char *KostonBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

/** What the skater selection says about a skater built by the player. */
static char *CustomBio[] = {
    " ",
    " ",
    "     Bio Not",
    "     Available",
    0,
};

// clang-format off
/**
 * The skaters. Each has, in this order:
 * - two costumes, each with its model and the smaller one for two players,
 * - ComboID,
 * - the parts of the model with these numbers: board, two wheels, head; then the neck,
 * - an unused number, the name, three unused checksums,
 * - eight boards: texture, name, tapes, then the points for ollie, speed, air, balance, turning,
 * - the abilities in the order of EStat (air, hangtime, ollie, speed, spin, landing,
 *   switch, rail balance, lip balance, manuals), the style and the stance,
 * - portrait, biography, whether he is available from the start,
 * - how he is turned in the menus, his animation there, his movie.
 */
SStats Stats[SkaterStatsCount] = {
    // Tony Hawk
    {
        {{"hawk2", "hawk2_L"}, {"hawk2b", "hawk2b"}},
        0,
        16, 17, 18, 15, 8,
        0, "Tony Hawk", 0x19B1A71F, 0x59BD3DD8, 0x52158AD3,
        {
            {"s2dBi04a.bmp", "Full Skull 99", 0, 0, 0, 0, 0, 0},
            {"s2dBi04a.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
            {"s2dBi04a.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
            {"s2dBi04a.bmp", "Coming Soon", 7, 2, 1, 1, 2, 0},
            {"s2dBi04a.bmp", "Coming Soon", 10, 3, 2, 2, 2, 0},
            {"s2dBi04a.bmp", "Coming Soon", 15, 5, 2, 2, 4, 0},
            {"s2dBi04a.bmp", "Coming Soon", 21, 6, 3, 3, 5, 0},
            {"s2dBi04a.bmp", "Coming Soon", 24, 7, 3, 3, 6, 0},
},
        {7, 5, 2, 6, 8, 5, 2, 2, 6, 7, STYLE_VERT, StanceGoofy},
        "s2face5.bmp", HawkBio, 1,
        0, 0, -4,
},
    // Bob Burnquist
    {
        {{"burnq2", "burnq2"}, {"burnq2b", "burnq2b"}},
        0x3000,
        16, 17, 18, 12, -5,
        4, "Bob Burnquist", 0x19CBB6A2, 0x5EB19FCC, 0x9989BF40,
        {
            {"s2dFi01b.bmp", "Brazil", 0, 0, 0, 0, 0, 0},
            {"s2dFi01b.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
            {"s2dFi01b.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
            {"s2dFi01b.bmp", "Coming Soon", 7, 2, 2, 2, 2, 0},
            {"s2dFi01b.bmp", "Coming Soon", 10, 3, 2, 2, 3, 0},
            {"s2dFi01b.bmp", "Coming Soon", 15, 4, 3, 3, 4, 0},
            {"s2dFi01b.bmp", "Coming Soon", 21, 5, 3, 3, 5, 0},
            {"s2dFi01b.bmp", "Coming Soon", 24, 6, 4, 4, 6, 0},
},
        {6, 5, 5, 5, 5, 3, 8, 2, 7, 4, STYLE_ALLAROUND, StanceRegular},
        "s2face1.bmp", BurnquistBio, 1,
        0, 0, -5,
},
    // Steve Caballero
    {
        {{"cab", "cab"}, {"cab2b", "cab2b"}},
        0xd000,
        16, 17, 18, 15, 0,
        1, "Steve Caballero", 0x87CAF65C, 0xDA8162BA, 0x4D46A154,
        {
            {"s2dPo01c.bmp", "Original Dragon", 0, 0, 0, 0, 0, 0},
            {"s2dPo01c.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
            {"s2dPo01c.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
            {"s2dPo01c.bmp", "Coming Soon", 7, 2, 2, 2, 2, 0},
            {"s2dPo01c.bmp", "Coming Soon", 10, 3, 3, 2, 2, 0},
            {"s2dPo01c.bmp", "Coming Soon", 15, 3, 4, 3, 3, 0},
            {"s2dPo01c.bmp", "Coming Soon", 21, 3, 5, 4, 3, 0},
            {"s2dPo01c.bmp", "Coming Soon", 24, 4, 6, 5, 4, 0},
},
        {6, 5, 5, 6, 3, 5, 5, 6, 5, 4, STYLE_ALLAROUND, StanceGoofy},
        "s2face2.bmp", CaballeroBio, 1,
        -600, 0, -2,
},
    // Kareem Campbell
    {
        {{"campb2", "campb2"}, {"campb2b", "campb2b"}},
        0x6000,
        16, 17, 18, 12, -7,
        1, "Kareem Campbell", 0x4CB23BA0, 0x2EB016A9, 0x48BBE151,
        {
            {"s2dCi01d.bmp", "Kareem Campbell", 0, 0, 0, 0, 0, 0},
            {"s2dCi01d.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
            {"s2dCi01d.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
            {"s2dCi01d.bmp", "Coming Soon", 7, 1, 2, 2, 2, 0},
            {"s2dCi01d.bmp", "Coming Soon", 10, 2, 3, 3, 2, 0},
            {"s2dCi01d.bmp", "Coming Soon", 15, 2, 4, 4, 3, 0},
            {"s2dCi01d.bmp", "Coming Soon", 21, 3, 5, 5, 3, 0},
            {"s2dCi01d.bmp", "Coming Soon", 24, 3, 6, 6, 4, 0},
},
        {7, 2, 6, 5, 8, 4, 5, 6, 2, 5, STYLE_STREET, StanceRegular},
        "s2face3.bmp", CampbellBio, 1,
        0, 0, -9,
},
    // Rune Glifberg
    {
        {{"glif2", "glif2"}, {"glif2b", "glif2b"}},
        0x8000,
        16, 17, 18, 12, -8,
        3, "Rune Glifberg", 0x74785085, 0xBAF82C20, 0xFBFDD452,
        {
            {"s2dFl01e.bmp", "Snake Eyes", 0, 0, 0, 0, 0, 0},
            {"s2dFl01e.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
            {"s2dFl01e.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
            {"s2dFl01e.bmp", "Coming Soon", 7, 2, 1, 1, 2, 0},
            {"s2dFl01e.bmp", "Coming Soon", 10, 3, 2, 2, 3, 0},
            {"s2dFl01e.bmp", "Coming Soon", 15, 4, 2, 2, 5, 0},
            {"s2dFl01e.bmp", "Coming Soon", 21, 5, 3, 3, 6, 0},
            {"s2dFl01e.bmp", "Coming Soon", 24, 6, 3, 3, 7, 0},
},
        {7, 7, 5, 6, 5, 3, 4, 4, 6, 3, STYLE_VERT, StanceRegular},
        "s2face4.bmp", GlifbergBio, 1,
        0, 0, -11,
},
    // Eric Koston
    {
        {{"koston", "koston"}, {"koston2b", "koston2b"}},
        0xe000,
        16, 17, 18, 15, 0,
        1, "Eric Koston", 0x87CAF65C, 0xDA8162BA, 0x4D46A154,
        {
            {"s2dGi01f.bmp", "Old Man", 0, 0, 0, 0, 0, 0},
            {"s2dGi01f.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
            {"s2dGi01f.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
            {"s2dGi01f.bmp", "Coming Soon", 7, 2, 2, 2, 2, 0},
            {"s2dGi01f.bmp", "Coming Soon", 10, 3, 3, 2, 2, 0},
            {"s2dGi01f.bmp", "Coming Soon", 15, 3, 4, 3, 3, 0},
            {"s2dGi01f.bmp", "Coming Soon", 21, 3, 5, 4, 3, 0},
            {"s2dGi01f.bmp", "Coming Soon", 24, 4, 6, 5, 4, 0},
},
        {4, 3, 7, 5, 4, 4, 7, 7, 3, 6, STYLE_STREET, StanceGoofy},
        "s2face6.bmp", KostonBio, 1,
        0, 0, -2,
},
    // Bucky Lasek
    {
        {{"lasek2", "lasek2"}, {"lasek2b", "lasek2b"}},
        0x5000,
        16, 17, 18, 12, -6,
        0, "Bucky Lasek", 0x27AEA97D, 0xA85230E0, 0x08C72375,
        {
            {"s2dBi01g.bmp", "Flame Bird", 0, 0, 0, 0, 0, 0},
            {"s2dBi01g.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
            {"s2dBi01g.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
            {"s2dBi01g.bmp", "Coming Soon", 7, 2, 1, 2, 2, 0},
            {"s2dBi01g.bmp", "Coming Soon", 10, 2, 2, 2, 3, 0},
            {"s2dBi01g.bmp", "Coming Soon", 15, 3, 2, 3, 5, 0},
            {"s2dBi01g.bmp", "Coming Soon", 21, 4, 3, 3, 6, 0},
            {"s2dBi01g.bmp", "Coming Soon", 24, 5, 3, 4, 7, 0},
},
        {7, 7, 3, 6, 7, 3, 5, 3, 7, 2, STYLE_VERT, StanceRegular},
        "s2face7.bmp", LasekBio, 1,
        0, 0, -7,
},
    // Rodney Mullen
    {
        {{"mullen", "mullen"}, {"mullen2b", "mullen2b"}},
        0x2000,
        16, 17, 18, 12, -5,
        4, "Rodney Mullen", 0x19CBB6A2, 0x5EB19FCC, 0x9989BF40,
        {
            {"s2dAt01h.bmp", "Scope", 0, 0, 0, 0, 0, 0},
            {"s2dAt01h.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
            {"s2dAt01h.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
            {"s2dAt01h.bmp", "Coming Soon", 7, 2, 2, 2, 2, 0},
            {"s2dAt01h.bmp", "Coming Soon", 10, 3, 2, 2, 3, 0},
            {"s2dAt01h.bmp", "Coming Soon", 15, 4, 3, 3, 4, 0},
            {"s2dAt01h.bmp", "Coming Soon", 21, 5, 3, 3, 5, 0},
            {"s2dAt01h.bmp", "Coming Soon", 24, 6, 4, 4, 6, 0},
},
        {2, 2, 6, 5, 8, 2, 8, 7, 2, 8, STYLE_STREET, StanceRegular},
        "s2face9.bmp", MullenBio, 1,
        0, 0, -2,
},
    // Chad Muska
    {
        {{"muska2", "muska2_L"}, {"muska2b", "muska2b"}},
        0x1000,
        16, 17, 18, 12, -5,
        1, "Chad Muska", 0x3C18FEE7, 0xEB2666C5, 0xF29F6D93,
        {
            {"s2dSh01i.bmp", "Kamikaze", 0, 0, 0, 0, 0, 0},
            {"s2dSh01i.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
            {"s2dSh01i.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
            {"s2dSh01i.bmp", "Coming Soon", 7, 2, 2, 2, 1, 0},
            {"s2dSh01i.bmp", "Coming Soon", 10, 2, 3, 3, 2, 0},
            {"s2dSh01i.bmp", "Coming Soon", 15, 3, 4, 4, 2, 0},
            {"s2dSh01i.bmp", "Coming Soon", 21, 3, 5, 5, 3, 0},
            {"s2dSh01i.bmp", "Coming Soon", 24, 4, 6, 6, 3, 0},
},
        {4, 3, 8, 6, 4, 7, 5, 8, 3, 2, STYLE_STREET, StanceRegular},
        "s2face8.bmp", MuskaBio, 1,
        -420, 0, -8,
},
    // Andrew Reynolds
    {
        {{"rynld2", "rynld2"}, {"rynld2b", "rynld2b"}},
        0x7000,
        16, 17, 18, 12, 7,
        1, "Andrew Reynolds", 0xDB6C5180, 0x0F557CCA, 0x46074169,
        {
            {"s2dBi01j.bmp", "Executioner", 0, 0, 0, 0, 0, 0},
            {"s2dBi01j.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
            {"s2dBi01j.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
            {"s2dBi01j.bmp", "Coming Soon", 7, 2, 2, 2, 1, 0},
            {"s2dBi01j.bmp", "Coming Soon", 10, 2, 2, 3, 2, 0},
            {"s2dBi01j.bmp", "Coming Soon", 15, 3, 3, 5, 2, 0},
            {"s2dBi01j.bmp", "Coming Soon", 21, 3, 4, 6, 3, 0},
            {"s2dBi01j.bmp", "Coming Soon", 24, 4, 5, 7, 3, 0},
},
        {4, 3, 8, 5, 5, 7, 4, 8, 4, 3, STYLE_STREET, StanceRegular},
        "s2face10.bmp", ReynoldsBio, 1,
        0, 0, -10,
},
    // Geoff Rowley
    {
        {{"rowley2", "rowley2"}, {"rowley2b", "rowley2b"}},
        0x4000,
        16, 17, 18, 12, -13,
        1, "Geoff Rowley", 0xE48875C7, 0xFE601E03, 0x3FE2DE21,
        {
            {"s2dFl01k.bmp", "Industrial", 0, 0, 0, 0, 0, 0},
            {"s2dFl01k.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
            {"s2dFl01k.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
            {"s2dFl01k.bmp", "Coming Soon", 7, 1, 2, 2, 2, 0},
            {"s2dFl01k.bmp", "Coming Soon", 10, 2, 2, 3, 2, 0},
            {"s2dFl01k.bmp", "Coming Soon", 15, 2, 3, 5, 3, 0},
            {"s2dFl01k.bmp", "Coming Soon", 21, 3, 4, 6, 3, 0},
            {"s2dFl01k.bmp", "Coming Soon", 24, 3, 5, 7, 4, 0},
},
        {6, 3, 6, 4, 5, 6, 4, 8, 7, 3, STYLE_STREET, StanceRegular},
        "s2face11.bmp", RowleyBio, 1,
        -500, 0, -6,
},
    // Elissa Steamer
    {
        {{"steam2", "steam2"}, {"steam2b", "steam2b"}},
        COMBO_STEAMER,
        16, 17, 18, 15, 0,
        1, "Elissa Steamer", 0x87CAF65C, 0xDA8162BA, 0x4D46A154,
        {
            {"s2dTo01l.bmp", "Pushin Up", 0, 0, 0, 0, 0, 0},
            {"s2dTo01l.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
            {"s2dTo01l.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
            {"s2dTo01l.bmp", "Coming Soon", 7, 2, 2, 2, 2, 0},
            {"s2dTo01l.bmp", "Coming Soon", 10, 3, 3, 2, 2, 0},
            {"s2dTo01l.bmp", "Coming Soon", 15, 3, 4, 3, 3, 0},
            {"s2dTo01l.bmp", "Coming Soon", 21, 3, 5, 4, 3, 0},
            {"s2dTo01l.bmp", "Coming Soon", 24, 4, 6, 5, 4, 0},
},
        {6, 4, 5, 5, 5, 4, 5, 6, 5, 5, STYLE_STREET, StanceRegular},
        "s2face12.bmp", SteamerBio, 1,
        -630, 1, -13,
},
    // Jamie Thomas
    {
        {{"thomas2", "thomas2"}, {"thomas2b", "thomas2b"}},
        0x9000,
        16, 17, 18, 12, -5,
        1, "Jamie Thomas", 0x19B1A71F, 0xA197689B, 0x90B3E1B3,
        {
            {"s2dZe01m.bmp", "Bloody Nose", 0, 0, 0, 0, 0, 0},
            {"s2dZe01m.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
            {"s2dZe01m.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
            {"s2dZe01m.bmp", "Coming Soon", 7, 2, 2, 2, 1, 0},
            {"s2dZe01m.bmp", "Coming Soon", 10, 2, 2, 3, 2, 0},
            {"s2dZe01m.bmp", "Coming Soon", 15, 3, 3, 4, 2, 0},
            {"s2dZe01m.bmp", "Coming Soon", 21, 4, 4, 5, 3, 0},
            {"s2dZe01m.bmp", "Coming Soon", 24, 5, 5, 6, 3, 0},
},
        {4, 3, 7, 6, 4, 8, 4, 7, 4, 3, STYLE_STREET, StanceRegular},
        "s2face13.bmp", ThomasBio, 1,
        0, 0, -12,
},
    // Created Skater
    {
        {{"mullen", "mullen"}, {"mullen", "mullen"}},
        0xb000,
        16, 17, 18, 12, -5,
        2, "Created Skater", 0xFB7CFA8B, 0xA1CFA04A, 0x956362BC,
        {
            {"s2dZe01n.bmp", "Smith Grind", 0, 0, 0, 0, 0, 0},
            {"s2dZe01n.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
            {"s2dZe01n.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
            {"s2dZe01n.bmp", "Coming Soon", 7, 2, 2, 2, 2, 0},
            {"s2dZe01n.bmp", "Coming Soon", 10, 3, 2, 3, 3, 0},
            {"s2dZe01n.bmp", "Coming Soon", 15, 4, 3, 3, 4, 0},
            {"s2dZe01n.bmp", "Coming Soon", 21, 4, 4, 4, 5, 0},
            {"s2dZe01n.bmp", "Coming Soon", 24, 5, 5, 5, 5, 0},
},
        {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, STYLE_VERT, StanceRegular},
        "s2face14.bmp", CustomBio, 1,
        0, 0, -3,
},
};
// clang-format on

/**
 * Boards that only built skaters can ride, after the eight of their own: texture,
 * name, tapes, then the points for ollie, speed, air, balance, turning.
 */
SBoard ExtraDecks[CustomBoardCount] = {
    {"s2dZe01n.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
    {"s2dZe01n.bmp", "Coming Soon", 0, 0, 0, 0, 0, 0},
    {"s2dZe01n.bmp", "Coming Soon", 3, 1, 1, 1, 1, 0},
    {"s2dZe01n.bmp", "Coming Soon", 7, 2, 1, 1, 2, 0},
    {"s2dZe01n.bmp", "Coming Soon", 10, 3, 2, 2, 2, 0},
    {"s2dZe01n.bmp", "Coming Soon", 15, 5, 2, 2, 4, 0},
    {"s2dZe01n.bmp", "Coming Soon", 21, 6, 3, 3, 5, 0},
    {"s2dZe01n.bmp", "Coming Soon", 24, 7, 3, 3, 6, 0},
    {"s2dZe01n.bmp", "Coming Soon", 24, 7, 3, 3, 6, 0},
    {"s2dZe01n.bmp", "Coming Soon", 24, 7, 3, 3, 6, 0},
    {"s2dZe01n.bmp", "Coming Soon", 24, 7, 3, 3, 6, 0},
    {"s2dZe01n.bmp", "Coming Soon", 24, 7, 3, 3, 6, 0},
};

// clang-format off
/**
 * The levels, with their goals. Each has, in this order:
 * - name, city, sound bank,
 * - whether it is a competition, an unused lock, the trigger file,
 * - scores for gold, silver and bronze, which only count in the competitions,
 * - picture, movie, place on the map, picture of the goals,
 * - money and medals that open it, crowd, more room for polygons with one and with two
 *   players, two masks of the trick tips it leaves out, whether a screen shows the movie,
 * - place and angles from which the camera starts, first and last number of the gaps,
 * - ten goals: type, number (a score, a count or a checksum), text, money, description
 *   and short description.
 */
SLevel Levels[LevelStatsCount] = {
    // The Hangar
    {
        "The Hangar", "Mullet Falls MT", "mar",
        false, false, "SkHan_T",
        0, 0, 0,
        "levna.bmp", -18, {2708, -25}, "s2levl07.bmp",
        0, 0, 0, {0, 0}, {0, 0}, 0,
        0, 0, 0, 0, 0, 0, 2700, 2799,
        {
            {GOAL_SCORE, 10000, 0, 100, "High Score - 10,000", "Score 10,000"},
            {GOAL_SCORE, 25000, 0, 250, "Pro Score - 25,000", "Score 25,000"},
            {GOAL_SCORE, 50000, 0, 500, "Mega Score - 50,000", "Score 50,000"},
            {GOAL_LETTERS, 0, 0, 200, "SKATE Letters", 0},
            {GOAL_ITEMS, 0xD0C4F2DA, "PILOT WINGS", 200, "Earn your Wings", 0},
            {GOAL_GAPS, 0, "Hangtime Gaps", 200, "Hangtime Gaps", 0},
            {GOAL_TARGETS, 5, "BARRELS", 100, "Barrel Hunt", 0},
            {GOAL_TRICK_GAPS, 0, "5-0", 100, "5-0 The Pipe", 0},
            {GOAL_TAPE, 0, 0, 100, "Secret Tape", 0},
            {GOAL_ALL_GOALS, 0, 0, 250, "Hanger Clear", 0},
},
},
    // School II
    {
        "School II", "Southern Cali", "school2",
        false, false, "SkSl2_T",
        0, 0, 0,
        "s2rend04.bmp", -19, {2668, -6}, "s2levl04.bmp",
        1000, 0, 0, {-20000, 0}, {0, 0}, 0,
        0, 0, 0, 0, 0, 0, 3300, 3799,
        {
            {GOAL_SCORE, 20000, 0, 150, "High Score - 20,000", 0},
            {GOAL_SCORE, 50000, 0, 250, "Pro Score - 50,000", 0},
            {GOAL_SCORE, 100000, 0, 500, "SICK Score! - 100,000", 0},
            {GOAL_LETTERS, 0, 0, 300, "Collect S-K-A-T-E", 0},
            {GOAL_GAPS, 0, "Roll Call Spots", 400, "Hit 4 Roll Call Spots", 0},
            {GOAL_ITEMS, 0x12F6063F, "Hall Passes", 300, "Collect 8 Hall Passes", 0},
            {GOAL_TARGETS, 5, "School Bells", 300, "Wallride 5 Bells", 0},
            {GOAL_TRICK_GAPS, 0, "Kickflip", 500, "Kickflip TC's Roof Gap", 0},
            {GOAL_TAPE, 0, 0, 500, "Find Hidden 411 Tape", 0},
            {GOAL_ALL_GOALS, 0, 0, 800, "School Cleared 100%", 0},
},
},
    // Marseille
    {
        "Marseille", "France", "mar",
        true, false, "SkMar_T",
        25000, 17500, 10000,
        "s2rend01.bmp", -17, {0, -21}, "s2levl01.bmp",
        4000, 0, 1, {0, 0}, {0, 0}, 0,
        4000, -800, 4000, 0, 2048, 0, 3000, 3299,
        {
            {GOAL_SCORE, 10000000, 0, 1000, "Temp Score", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Temp Score", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Temp Score", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Temp Score", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Temp Score", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Temp Score", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Temp Score", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Temp Score", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Temp Score", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Temp Score", 0},
},
},
    // NY City
    {
        "NY City", "New York", "ny",
        false, false, "SkNY_T",
        0, 0, 0,
        "s2rend03.bmp", -20, {3238, -24}, "s2levl03.bmp",
        0, 1, 0, {-20000, -20000}, {0, 0}, 0,
        0, 0, 0, 0, 0, 0, 2400, 2499,
        {
            {GOAL_SCORE, 30000, 0, 1000, "High Score 30,000", 0},
            {GOAL_SCORE, 75000, 0, 1500, "Pro Score 75,000", 0},
            {GOAL_SCORE, 150000, 0, 3000, "Mega Score 150,000", 0},
            {GOAL_LETTERS, 0, 0, 500, "SKATE Letters", 0},
            {GOAL_GAPS, 0, 0, 500, "Gotham Gaps", 0},
            {GOAL_ITEMS, 0x41627C82, "SUBWAY TOKENS", 2000, "Ride the Rails", 0},
            {GOAL_SCORE, 15000, 0, 1000, "Placeholder Score", 0},
            {GOAL_TRICK_GAPS, 0, "Smith", 2000, "Smith the Pit", 0},
            {GOAL_TAPE, 0, 0, 1000, "Secret Tape", 0},
            {GOAL_ALL_GOALS, 0, 0, 1000, "NY Clear", 0},
},
},
    // Venice Beach
    {
        "Venice Beach", "California", "mar",
        false, false, "SkVen_T",
        0, 0, 0,
        "levna.bmp", -18, {2668, -6}, "s2levl06.bmp",
        10000, 0, 0, {0, 0}, {0, 0}, 0,
        0, 0, 0, 0, 0, 0, 3600, 3699,
        {
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Ten Million!", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Ten Million!", 0},
},
},
    // SkateStreet
    {
        "SkateStreet", "Ventura", "ss",
        true, false, "SkSS_T",
        // A mistake: these three go from bronze to gold, so the judges take 15,000 points for a gold medal's score.
        15000, 26250, 37500,
        "s2rend02.bmp", -21, {2638, -8}, "s2levl02.bmp",
        20000, 0, 1, {25000, 25000}, {0, 0}, 0,
        -59000, -4000, 18000, 0, 2048, 0, 2100, 2199,
        {
            {GOAL_SCORE, 15000, 0, 4000, "BRONZE MEDAL", 0},
            {GOAL_SCORE, 26250, 0, 15000, "SILVER MEDAL", 0},
            {GOAL_SCORE, 37500, 0, 19000, "GOLD MEDAL", 0},
            {GOAL_SCORE, 999999, 0, 1000, "Almost a Million!", 0},
            {GOAL_SCORE, 999999, 0, 1000, "Almost a Million!", 0},
            {GOAL_SCORE, 999999, 0, 1000, "Almost a Million!", 0},
            {GOAL_SCORE, 999999, 0, 1000, "Almost a Million!", 0},
            {GOAL_SCORE, 999999, 0, 1000, "Almost a Million!", 0},
            {GOAL_SCORE, 999999, 0, 1000, "Almost a Million!", 0},
            {GOAL_SCORE, 999999, 0, 1000, "Almost a Million!", 0},
},
},
    // Philadelphia
    {
        "Philadelphia", "Pennsylvania", "philly",
        false, false, "SkPh_T",
        0, 0, 0,
        "s2rend05.bmp", -22, {3148, -23}, "s2levl05.bmp",
        0, 2, 0, {-20000, -20000}, {0, 0}, 0,
        0, 0, 0, 0, 0, 0, 2500, 2599,
        {
            {GOAL_SCORE, 50000, 0, 1000, "High Score 50,000", 0},
            {GOAL_SCORE, 150000, 0, 2500, "Pro Score 150,000", 0},
            {GOAL_SCORE, 250000, 0, 10000, "Mega Score 250,000", 0},
            {GOAL_LETTERS, 0, 0, 13500, "SKATE Letters", 0},
            {GOAL_GAPS, 0, 0, 10000, "THPS Park Gaps", 0},
            {GOAL_ITEMS, 0xF77A8605, "LIBERTY BELLS", 10000, "Let Freedom Ring", 0},
            {GOAL_SCORE, 1000, 0, 1000, "Placeholder Score", 0},
            {GOAL_TRICK_GAPS, 0, "Feeble", 20000, "Feeble Phone Line", 0},
            {GOAL_TAPE, 0, 0, 2000, "Secret Tape", 0},
            {GOAL_ALL_GOALS, 0, 0, 2500, "Philly Clear", 0},
},
},
    // The Bullring
    {
        "The Bullring", "Mexico", "mar",
        true, false, "SkBul_T",
        50000, 35000, 20000,
        "levna.bmp", -18, {2732, -5}, "s2levl08.bmp",
        100000, 0, 0, {0, 0}, {0, 0}, 0,
        0, 0, 0, 0, 0, 0, 4500, 4599,
        {
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Ten Million!", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Ten Million!", 0},
},
},
    // demo park
    {
        "demo park", "", "",
        false, true, "",
        0, 0, 0,
        "", 0, {0, 0}, "",
        0, 0, 0, {0, 0}, {0, 0}, 1,
        0, 0, 0, 0, 0, 0, 0, 0,
        {
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Ten Million!", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Ten Million!", 0},
},
},
    // The entry that ends the list
    {
        "", "", "",
        false, true, "",
        0, 0, 0,
        "", 0, {0, 0}, "",
        0, 0, 0, {0, 0}, {0, 0}, 1,
        0, 0, 0, 0, 0, 0, 0, 0,
        {
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Ten Million!", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Ten Million!", 0},
},
},
};
// clang-format on

/** Skater light of the parks built in the park editor. */
SLight Skater_DefaultLight = {{{0, ONE, 0}, {0, -ONE, 0}, {-3857, 0, 1380}}, 0, {{640, 2944, 320}, {640, 2944, 320}, {640, 2944, 320}}, 0, {2176, 2176, 2176}};

/** Light of a level on Mars, which the game does not have. Nothing uses it. */
SLight Skater_MarsLight = {{{0, ONE, 0}, {0, -ONE, 0}, {-3857, 0, 1380}}, 0, {{192, 786, 3072}, {192, 705, 2628}, {192, 1088, 1992}}, 0, {1664, 1664, 1664}};

// clang-format off
/**
 * Skater light of each level: the directions of three lights, how much red of each
 * light there is, then green and blue, and the color of the ambient light.
 */
SLight Skater_LevelLight[10] = {
    // The Hangar
    {{{0, ONE, 0}, {0, -ONE, 0}, {0, 0, ONE}}, 0,
     {{640, 2944, 320}, {640, 2944, 320}, {640, 2944, 320}}, 0,
     {2176, 2176, 2176}},
    // School II
    {{{0, ONE, 0}, {0, -ONE, 0}, {0, 0, ONE}}, 0,
     {{640, 2944, 320}, {640, 2944, 320}, {640, 2944, 320}}, 0,
     {2176, 2176, 2176}},
    // Marseille
    {{{0, ONE, 0}, {0, -ONE, 0}, {-3857, 0, 1380}}, 0,
     {{192, 786, 3072}, {192, 705, 2628}, {192, 1088, 1992}}, 0,
     {1664, 1664, 1664}},
    // NY City
    {{{0, ONE, 0}, {0, -ONE, 0}, {0, 0, ONE}}, 0,
     {{1344, ONE, 576}, {1110, ONE, 576}, {992, ONE, 576}}, 0,
     {704, 704, 896}},
    // Venice Beach
    {{{0, ONE, 0}, {0, -ONE, 0}, {0, 0, ONE}}, 0,
     {{640, 2944, 320}, {640, 2944, 320}, {640, 2944, 320}}, 0,
     {2176, 2176, 2176}},
    // SkateStreet
    {{{0, ONE, 0}, {0, -ONE, 0}, {-1567, 0, 3784}}, 0,
     {{896, 4648, 1920}, {677, 4648, 1920}, {177, 5248, 1920}}, 0,
     {1396, 1396, 1536}},
    // Philadelphia
    {{{0, ONE, 0}, {0, -ONE, 0}, {-799, 0, 4017}}, 0,
     {{704, 6016, 2240}, {960, 6016, 2205}, {832, 6016, 2205}}, 0,
     {1664, 1664, 1664}},
    // The Bullring
    {{{0, ONE, 0}, {0, -ONE, 0}, {0, 0, ONE}}, 0,
     {{640, 2944, 320}, {640, 2944, 320}, {640, 2944, 320}}, 0,
     {2176, 2176, 2176}},
    // demo park
    {{{0, ONE, 0}, {0, -ONE, 0}, {0, 0, ONE}}, 0,
     {{640, 2944, 320}, {640, 2944, 320}, {640, 2944, 320}}, 0,
     {2176, 2176, 2176}},
    // The entry that ends the list
    {{{0, ONE, 0}, {0, -ONE, 0}, {799, 0, ONE}}, 0,
     {{1600, 3163, ONE}, {832, 2181, ONE}, {832, ONE, ONE}}, 0,
     {1408, 1152, 1408}},
};
// clang-format on
