// STATS.cpp -- The skaters with their boards and logos, the levels with their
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
static Uint8 VertStatModifiers[NUMSTATS] = {2, 1, -1, 2, 1, -1, 0, -2, 0, -2};

/** What the street style adds to and takes from each skill, in the same order. */
static Uint8 StreetStatModifiers[NUMSTATS] = {-1, -2, 1, 1, -1, 1, 1, 1, -2, 1};

/** The style in between leaves the skills alone. */
static Uint8 AllAroundStatModifiers[NUMSTATS] = {};

Uint8 *StatModifiers[NUM_STYLES] = {VertStatModifiers, StreetStatModifiers, AllAroundStatModifiers};

/** Checksums of the billboards that show the skater's logos, ended by a 0. */
Uint32 DynamicLogoChecksums[] = {0x608D2937, 0x1151121A, 0xE80D5664, 0x80AE04A6, 0x5F5B1AE8, 0x8F9C07C3, 0x72F76064, 0xF207A90C, 0xF210CC10, 0x177367BF, 0x477B70C5, 0x2CBC3CD0, 0};

/** Company logos for the McSqueeb costume. DYNAMICLOGO.cpp has the same list; nothing uses either. */
char *McSqueebLogos[] = {
    "DXMICK01.bmp",
    "DXMICK02.bmp",
    "DXMICK03.bmp",
    "DXMICK04.bmp",
    0,
};

/** Company logos shown for Tony Hawk. */
char *TonyLogoList[] = {
    "DAAdio01.bmp",
    "DAAdio02.bmp",
    "DAAdio03.bmp",
    "DAAdio04.bmp",
    "D_BIRD01.bmp",
    "D_BIRD02.bmp",
    "D_BIRD03.bmp",
    "D_BIRD04.bmp",
    "D_FURY01.bmp",
    "D_FURY02.bmp",
    "D_FURY03.bmp",
    "D_FURY04.bmp",
    "DaQUIC01.bmp",
    "DaQUIC02.bmp",
    "DaQUIC03.bmp",
    "DaQUIC04.bmp",
    0,
};

/** Company logos shown for Jamie Thomas. */
char *JamieLogoList[] = {
    "DmCIRC01.bmp",
    "DmCIRC02.bmp",
    "DmCIRC03.bmp",
    "DmCIRC04.bmp",
    "DmINNE11.bmp",
    "DmINNE12.bmp",
    "DmINNE13.bmp",
    "DmINNE14.bmp",
    "DmINNE22.bmp",
    "DmINNE23.bmp",
    "DmINNE24.bmp",
    "DmZERO01.bmp",
    "DmZERO02.bmp",
    "DmZERO03.bmp",
    "DmZERO04.bmp",
    "DmMONS01.bmp",
    "DmMONS02.bmp",
    "DmMONS03.bmp",
    "DmMONS04.bmp",
    "DmMONS11.bmp",
    "DmMONS12.bmp",
    "DmMONS13.bmp",
    "DmMONS14.bmp",
    "DmCROS02.bmp",
    0,
};

/** Company logos shown for Andrew Reynolds. */
char *AndrewLogoList[] = {
    "DjEMER01.bmp",
    "DjEMER02.bmp",
    "DjEMER03.bmp",
    "DjEMER04.bmp",
    "D_BIRD01.bmp",
    "D_BIRD02.bmp",
    "D_BIRD03.bmp",
    "D_BIRD04.bmp",
    "D_FOUR01.bmp",
    "D_FOUR02.bmp",
    "D_FOUR03.bmp",
    "D_FOUR04.bmp",
    "D_INDY01.bmp",
    "D_INDY02.bmp",
    "D_INDY03.bmp",
    "D_INDY04.bmp",
    0,
};

/** Company logos shown for Bob Burnquist. */
char *BobLogoList[] = {
    "DbHURL11.bmp",
    "DbHURL12.bmp",
    "DbHURL13.bmp",
    "DbHURL14.bmp",
    "DbHURL21.bmp",
    "DbHURL22.bmp",
    "DbHURL23.bmp",
    "DbHURL24.bmp",
    "DbHURL01.bmp",
    "DbHURL02.bmp",
    "DbHURL03.bmp",
    "DbHURL04.bmp",
    "D_ES__01.bmp",
    "D_ES__02.bmp",
    "D_ES__03.bmp",
    "D_ES__04.bmp",
    "DbFIRM01.bmp",
    "DbFIRM02.bmp",
    "DbFIRM03.bmp",
    "DbFIRM04.bmp",
    "DbOAKL01.bmp",
    "DbOAKL02.bmp",
    "DbOAKL03.bmp",
    "DbOAKL04.bmp",
    0,
};

/** Company logos shown for Bucky Lasek. */
char *BuckyLogoList[] = {
    "DgAIRW21.bmp",
    "DgAIRW22.bmp",
    "DgAIRW23.bmp",
    "DgAIRW24.bmp",
    "D_BIRD01.bmp",
    "D_BIRD02.bmp",
    "D_BIRD03.bmp",
    "D_BIRD04.bmp",
    "D_INDY01.bmp",
    "D_INDY02.bmp",
    "D_INDY03.bmp",
    "D_INDY04.bmp",
    "DgBILL01.bmp",
    "DgBILL02.bmp",
    "DgBILL03.bmp",
    "DgBILL04.bmp",
    0,
};

/** Company logos shown for Chad Muska. */
char *ChadLogoList[] = {
    "DiSHOR01.bmp",
    "DiSHOR02.bmp",
    "DiSHOR03.bmp",
    "DiSHOR04.bmp",
    "DiCIRC01.bmp",
    "DiCIRC02.bmp",
    "DiCIRC03.bmp",
    "DiCIRC04.bmp",
    "D_TSA_01.bmp",
    "D_TSA_02.bmp",
    "D_TSA_03.bmp",
    "D_TSA_04.bmp",
    "DiGHET01.bmp",
    "DiGHET02.bmp",
    "DiGHET03.bmp",
    "DiGHET04.bmp",
    0,
};

/** Company logos shown for Elissa Steamer. */
char *ElissaLogoList[] = {
    "DlETNI01.bmp",
    "DlETNI02.bmp",
    "DlETNI03.bmp",
    "DlETNI04.bmp",
    "D_TSA_01.bmp",
    "D_TSA_02.bmp",
    "D_TSA_03.bmp",
    "D_TSA_04.bmp",
    "DlTOYM01.bmp",
    "DlTOYM02.bmp",
    "DlTOYM03.bmp",
    "DlTOYM04.bmp",
    "DlSKAT01.bmp",
    "DlSKAT02.bmp",
    "DlSKAT03.bmp",
    "DlSKAT04.bmp",
    0,
};

/** Company logos shown for Eric Koston. */
char *EricLogoList[] = {
    "DfROYA01.bmp",
    "DfROYA02.bmp",
    "DfROYA03.bmp",
    "DfROYA04.bmp",
    "D_ES__01.bmp",
    "D_ES__02.bmp",
    "D_ES__03.bmp",
    "D_ES__04.bmp",
    "D_FOUR01.bmp",
    "D_FOUR02.bmp",
    "D_FOUR03.bmp",
    "D_FOUR04.bmp",
    "DfGIRL01.bmp",
    "DfGIRL02.bmp",
    "DfGIRL03.bmp",
    "DfGIRL04.bmp",
    0,
};

/** Company logos shown for Geoff Rowley. */
char *GeoffLogoList[] = {
    "D_FLIP01.bmp",
    "D_FLIP02.bmp",
    "D_FLIP03.bmp",
    "D_FLIP04.bmp",
    "D_VOLC01.bmp",
    "D_VOLC02.bmp",
    "D_VOLC03.bmp",
    "D_VOLC04.bmp",
    "D_VOLC11.bmp",
    "D_VOLC12.bmp",
    "D_VOLC13.bmp",
    "D_VOLC14.bmp",
    "D_FURY01.bmp",
    "D_FURY02.bmp",
    "D_FURY03.bmp",
    "D_FURY04.bmp",
    "DkRICT01.bmp",
    "DkRICT02.bmp",
    "DkRICT03.bmp",
    "DkRICT04.bmp",
    0,
};

/** Company logos shown for Kareem Campbell. */
char *KareemLogoList[] = {
    "DdCITY01.bmp",
    "DdCITY02.bmp",
    "DdCITY03.bmp",
    "DdCITY04.bmp",
    "D_AXIO01.bmp",
    "D_AXIO02.bmp",
    "D_AXIO03.bmp",
    "D_AXIO04.bmp",
    "DdALPH01.bmp",
    "DdALPH02.bmp",
    "DdALPH03.bmp",
    "DdALPH04.bmp",
    "DdBROO01.bmp",
    "DdBROO02.bmp",
    "DdBROO03.bmp",
    "DdBROO04.bmp",
    0,
};

/** Company logos shown for Rodney Mullen. */
char *RodneyLogoList[] = {
    "DhDARK01.bmp",
    "DhDARK02.bmp",
    "DhDARK03.bmp",
    "DhDARK04.bmp",
    "DhDARK21.bmp",
    "DhDARK22.bmp",
    "DhDARK23.bmp",
    "DhDARK24.bmp",
    "DhMATI01.bmp",
    "DhMATI02.bmp",
    "DhMATI03.bmp",
    "DhMATI04.bmp",
    "DhSPEE01.bmp",
    "DhSPEE02.bmp",
    "DhSPEE03.bmp",
    "DhSPEE04.bmp",
    "DhTENS01.bmp",
    "DhTENS02.bmp",
    "DhTENS03.bmp",
    "DhTENS04.bmp",
    0,
};

/** Company logos shown for Rune Glifberg. */
char *RuneLogoList[] = {
    "D_VOLC01.bmp",
    "D_VOLC02.bmp",
    "D_VOLC03.bmp",
    "D_VOLC04.bmp",
    "D_VOLC11.bmp",
    "D_VOLC12.bmp",
    "D_VOLC13.bmp",
    "D_VOLC14.bmp",
    "D_FLIP01.bmp",
    "D_FLIP02.bmp",
    "D_FLIP03.bmp",
    "D_FLIP04.bmp",
    "D_AXIO01.bmp",
    "D_AXIO02.bmp",
    "D_AXIO03.bmp",
    "D_AXIO04.bmp",
    "DeDIAK01.bmp",
    "DeDIAK02.bmp",
    "DeDIAK03.bmp",
    "DeDIAK04.bmp",
    0,
};

/** Company logos shown for Steve Caballero. */
char *SteveLogoList[] = {
    "DcDRAG01.bmp",
    "DcDRAG02.bmp",
    "DcDRAG03.bmp",
    "DcDRAG04.bmp",
    "DcBRIG01.bmp",
    "DcBRIG02.bmp",
    "DcBRIG03.bmp",
    "DcBRIG04.bmp",
    "DcKRUX01.bmp",
    "DcKRUX02.bmp",
    "DcKRUX03.bmp",
    "DcKRUX04.bmp",
    "DcREDD01.bmp",
    "DcREDD02.bmp",
    "DcREDD03.bmp",
    "DcREDD04.bmp",
    0,
};

/** Company logos shown for Officer Dick. */
char *Secret1LogoList[] = {
    "DtDIC101.bmp",
    "DtDIC102.bmp",
    "DtDIC103.bmp",
    "DtDIC104.bmp",
    "DtDIC201.bmp",
    "DtDIC202.bmp",
    "DtDIC203.bmp",
    "DtDIC204.bmp",
    "DtDIC301.bmp",
    "DtDIC302.bmp",
    "DtDIC303.bmp",
    "DtDIC304.bmp",
    "D_Neve01.bmp",
    "D_Neve01.bmp",
    "D_Neve01.bmp",
    "D_Neve01.bmp",
    0,
};

/** Company logos shown for Private Carrera. */
char *Secret2LogoList[] = {
    "D_Neve01.bmp",
    "D_Neve02.bmp",
    "D_Neve03.bmp",
    "D_Neve04.bmp",
    "DvCAR101.bmp",
    "DvCAR102.bmp",
    "DvCAR103.bmp",
    "DvCAR104.bmp",
    "DvCAR201.bmp",
    "DvCAR202.bmp",
    "DvCAR203.bmp",
    "DvCAR204.bmp",
    "DvCAR301.bmp",
    "DvCAR302.bmp",
    "DvCAR303.bmp",
    "DvCAR304.bmp",
    0,
};

/** Company logos shown for Spider-Man. */
char *SpiderManLogos[] = {
    "DsSpi101.bmp",
    "DsSpi102.bmp",
    "DsSpi103.bmp",
    "DsSpi104.bmp",
    "DsSpi201.bmp",
    "DsSpi202.bmp",
    "DsSpi203.bmp",
    "DsSpi204.bmp",
    "DsSpi301.bmp",
    "DsSpi302.bmp",
    "DsSpi303.bmp",
    "DsSpi304.bmp",
    "DsSpi401.bmp",
    "DsSpi402.bmp",
    "DsSpi403.bmp",
    "DsSpi404.bmp",
    0,
};

/** Company logos shown for the skaters the player makes. */
char *CustomLogoList[] = {
    "D_BIRD01.bmp",
    "D_BIRD02.bmp",
    "D_BIRD03.bmp",
    "D_BIRD04.bmp",
    "DmZERO01.bmp",
    "DmZERO02.bmp",
    "DmZERO03.bmp",
    "DmZERO04.bmp",
    "DbFIRM01.bmp",
    "DbFIRM02.bmp",
    "DbFIRM03.bmp",
    "DbFIRM04.bmp",
    "DiSHOR01.bmp",
    "DiSHOR02.bmp",
    "DiSHOR03.bmp",
    "DiSHOR04.bmp",
    "DlTOYM01.bmp",
    "DlTOYM02.bmp",
    "DlTOYM03.bmp",
    "DlTOYM04.bmp",
    "DfGIRL01.bmp",
    "DfGIRL02.bmp",
    "DfGIRL03.bmp",
    "DfGIRL04.bmp",
    "D_FLIP01.bmp",
    "D_FLIP02.bmp",
    "D_FLIP03.bmp",
    "D_FLIP04.bmp",
    "DdCITY01.bmp",
    "DdCITY02.bmp",
    "DdCITY03.bmp",
    "DdCITY04.bmp",
    "DhTENS01.bmp",
    "DhTENS02.bmp",
    "DhTENS03.bmp",
    "DhTENS04.bmp",
    "DcBRIG01.bmp",
    "DcBRIG02.bmp",
    "DcBRIG03.bmp",
    "DcBRIG04.bmp",
    0,
};

// clang-format off
/**
 * The skaters. Each has, in this order:
 * - up to four costumes, each with its model and the smaller one for two players,
 * - the full and the short name,
 * - eight boards: texture, name, cost, ollie, speed, balance, two unused numbers,
 * - the abilities in the order of EStat (air, hangtime, ollie, speed, spin, landing,
 *   switch, rail balance, lip balance, manuals), the style and the stance,
 * - portrait, biography, whether he is available from the start, flags,
 * - how he is turned in the menus, his animation there, his movie, the list of his logos.
 */
SStats Stats[SkaterStatsCount] = {
    // Tony Hawk
    {
        {
            {"hawk2", "hawk2_L"},
            {"hawk2b", "hawk2b"},
            {"secret4", "secre4_L"},
            {0, 0},
},
        "Tony Hawk", "Tony",
        {
            {"s2dBi01a.bmp", "Full Skull 99", 0, 1, 1, 1, 0, 0},
            {"s2dBi02a.bmp", "Falcon3", 0, 2, 1, 1, 0, 0},
            {"s2dBi03a.bmp", "Falcon 2", 0, 2, 2, 1, 0, 0},
            {"s2dBi04a.bmp", "Pterodactyl", 0, 3, 2, 3, 0, 0},
            {"s2dBi05a.bmp", "Birdman Head", 0, 4, 3, 3, 0, 0},
            {"s2dBi06a.bmp", "Falcon", 0, 4, 3, 4, 0, 0},
            {"s2dBi07a.bmp", "Hawk", 0, 4, 5, 4, 0, 0},
            {"s2dBi08a.bmp", "Birdman", 0, 5, 5, 5, 0, 0},
},
        {7, 5, 2, 6, 8, 5, 2, 2, 6, 7, STYLE_VERT, StanceGoofy},
        "s2face5.bmp", HawkBio, 1, SKATER_COSTUME3_LOCKED,
        0, 0, -19, TonyLogoList,
},
    // Bob Burnquist
    {
        {
            {"burnq2", "burnq_L"},
            {"burnq2b", "burnq2bL"},
            {0, 0},
            {0, 0},
},
        "Bob Burnquist", "Bob",
        {
            {"s2dFi01b.bmp", "Stamp", 0, 1, 1, 1, 0, 0},
            {"s2dFi02b.bmp", "Stencil Enforcer", 0, 2, 1, 1, 0, 0},
            {"s2dFi03b.bmp", "Shadow", 0, 2, 2, 1, 0, 0},
            {"s2dFi04b.bmp", "Cigar", 0, 3, 2, 3, 0, 0},
            {"s2dFi05b.bmp", "Can't Stop", 0, 4, 3, 3, 0, 0},
            {"s2dFi06b.bmp", "Maestro", 0, 4, 3, 4, 0, 0},
            {"s2dFi07b.bmp", "Can't Stop Bob", 0, 4, 5, 4, 0, 0},
            {"s2dFi08b.bmp", "Football", 0, 5, 5, 5, 0, 0},
},
        {6, 5, 5, 5, 5, 3, 8, 2, 7, 4, STYLE_ALLAROUND, StanceRegular},
        "s2face1.bmp", BurnquistBio, 1, 0,
        -150, 0, -20, BobLogoList,
},
    // Steve Caballero
    {
        {
            {"cab", "cab_L"},
            {"cab2b", "cab2b_L"},
            {0, 0},
            {0, 0},
},
        "Steve Caballero", "Steve",
        {
            {"s2dPo01c.bmp", "Original Dragon '80", 0, 1, 1, 1, 0, 0},
            {"s2dPo02c.bmp", "Chinese '86", 0, 2, 1, 1, 0, 0},
            {"s2dPo03c.bmp", "Bats '87", 0, 2, 2, 1, 0, 0},
            {"s2dPo04c.bmp", "Animal Chin '88", 0, 3, 2, 3, 0, 0},
            {"s2dPo05c.bmp", "Mask '89", 0, 4, 3, 3, 0, 0},
            {"s2dPo06c.bmp", "Guitar '90", 0, 4, 3, 4, 0, 0},
            {"s2dPo07c.bmp", "Gundam '95", 0, 4, 5, 4, 0, 0},
            {"s2dPo08c.bmp", "Brigade '00", 0, 5, 5, 5, 0, 0},
},
        {6, 5, 5, 6, 3, 5, 5, 6, 5, 4, STYLE_ALLAROUND, StanceGoofy},
        "s2face2.bmp", CaballeroBio, 1, 0,
        60, 0, -21, SteveLogoList,
},
    // Kareem Campbell
    {
        {
            {"campb2", "campb2_L"},
            {"campb2b", "campb2bL"},
            {0, 0},
            {0, 0},
},
        "Kareem Campbell", "Kareem",
        {
            {"s2dCi01d.bmp", "CityStars.com", 0, 1, 1, 1, 0, 0},
            {"s2dCi02d.bmp", "Dwella", 0, 2, 1, 1, 0, 0},
            {"s2dCi03d.bmp", "Splash", 0, 2, 2, 1, 0, 0},
            {"s2dCi04d.bmp", "Silhoette", 0, 3, 2, 3, 0, 0},
            {"s2dCi05d.bmp", "Needle to the Record", 0, 4, 3, 3, 0, 0},
            {"s2dCi06d.bmp", "Rapper", 0, 4, 3, 4, 0, 0},
            {"s2dCi07d.bmp", "Performance", 0, 4, 5, 4, 0, 0},
            {"s2dCi08d.bmp", "Biker", 0, 5, 5, 5, 0, 0},
},
        {7, 2, 6, 5, 8, 4, 5, 6, 2, 5, STYLE_STREET, StanceRegular},
        "s2face3.bmp", CampbellBio, 1, 0,
        -300, 0, -22, KareemLogoList,
},
    // Rune Glifberg
    {
        {
            {"glif2", "glif_L"},
            {"glif2b", "glif2b_L"},
            {0, 0},
            {0, 0},
},
        "Rune Glifberg", "Rune",
        {
            {"s2dFl01e.bmp", "New Wave", 0, 1, 1, 1, 0, 0},
            {"s2dFl02e.bmp", "Smiley Face", 0, 1, 2, 1, 0, 0},
            {"s2dFl03e.bmp", "Multi", 0, 2, 2, 1, 0, 0},
            {"s2dFl04e.bmp", "Mother Earth", 0, 2, 3, 3, 0, 0},
            {"s2dFl07e.bmp", "Euro-Flair", 0, 3, 3, 3, 0, 0},
            {"s2dFl06e.bmp", "King of Copenhagen", 0, 4, 4, 3, 0, 0},
            {"s2dFl05e.bmp", "Dragon", 0, 5, 4, 4, 0, 0},
            {"s2dFl08e.bmp", "Red Elephant", 0, 5, 5, 5, 0, 0},
},
        {7, 7, 5, 6, 5, 3, 4, 4, 6, 3, STYLE_VERT, StanceRegular},
        "s2face4.bmp", GlifbergBio, 1, 0,
        -4050, 0, -23, RuneLogoList,
},
    // Eric Koston
    {
        {
            {"koston", "koston_L"},
            {"koston2b", "kosto2bL"},
            {0, 0},
            {0, 0},
},
        "Eric Koston", "Eric",
        {
            {"s2dGi01f.bmp", "Old Man", 0, 1, 1, 1, 0, 0},
            {"s2dGi02f.bmp", "Flag Series", 0, 1, 2, 1, 0, 0},
            {"s2dGi03f.bmp", "Dog", 0, 2, 2, 1, 0, 0},
            {"s2dGi04f.bmp", "Baseball", 0, 2, 3, 3, 0, 0},
            {"s2dGi05f.bmp", "Luche Libre", 0, 3, 3, 3, 0, 0},
            {"s2dGi06f.bmp", "Basketball", 0, 4, 4, 3, 0, 0},
            {"s2dGi07f.bmp", "Boombox", 0, 5, 4, 4, 0, 0},
            {"s2dGi08f.bmp", "OG 2000", 0, 5, 5, 5, 0, 0},
},
        {4, 3, 7, 5, 4, 4, 7, 7, 3, 6, STYLE_STREET, StanceGoofy},
        "s2face6.bmp", KostonBio, 1, 0,
        240, 0, -24, EricLogoList,
},
    // Bucky Lasek
    {
        {
            {"lasek2", "lasek_L"},
            {"lasek2b", "lasek2bL"},
            {0, 0},
            {0, 0},
},
        "Bucky Lasek", "Bucky",
        {
            {"s2dBi01g.bmp", "Flame Bird", 0, 1, 1, 1, 0, 0},
            {"s2dBi02g.bmp", "Giant B", 0, 1, 2, 1, 0, 0},
            {"s2dBi03g.bmp", "Eatin' Bird", 0, 2, 2, 1, 0, 0},
            {"s2dBi04g.bmp", "The End", 0, 2, 3, 3, 0, 0},
            {"s2dBi05g.bmp", "Bird", 0, 3, 3, 3, 0, 0},
            {"s2dBi06g.bmp", "Bucky and the Bird", 0, 4, 4, 3, 0, 0},
            {"s2dBi07g.bmp", "Cat Killer", 0, 5, 4, 4, 0, 0},
            {"s2dBi08g.bmp", "Bucky 1", 0, 5, 5, 5, 0, 0},
},
        {7, 7, 3, 6, 7, 3, 5, 3, 7, 2, STYLE_VERT, StanceRegular},
        "s2face7.bmp", LasekBio, 1, 0,
        30, 0, -25, BuckyLogoList,
},
    // Rodney Mullen
    {
        {
            {"mullen", "mullen_L"},
            {"mullen2b", "mulln2bL"},
            {0, 0},
            {0, 0},
},
        "Rodney Mullen", "Rodney",
        {
            {"s2dAt01h.bmp", "Scope", 0, 1, 1, 1, 0, 0},
            {"s2dAt02h.bmp", "3D Bunny", 0, 2, 1, 1, 0, 0},
            {"s2dAt03h.bmp", "Bunny Crest", 0, 2, 2, 1, 0, 0},
            {"s2dAt04h.bmp", "3D Bar Logo", 0, 2, 3, 3, 0, 0},
            {"s2dAt05h.bmp", "I.D. Series", 0, 3, 3, 3, 0, 0},
            {"s2dAt06h.bmp", "Stealth", 0, 4, 4, 3, 0, 0},
            {"s2dAt08h.bmp", "Bar Logo", 0, 4, 5, 4, 0, 0},
            {"s2dAt07h.bmp", "Hunny Bunny", 0, 5, 5, 5, 0, 0},
},
        {2, 2, 6, 5, 8, 2, 8, 7, 2, 8, STYLE_STREET, StanceRegular},
        "s2face9.bmp", MullenBio, 1, 0,
        -210, 0, -26, RodneyLogoList,
},
    // Chad Muska
    {
        {
            {"muska2", "muska2_L"},
            {"muska2b", "muska2bL"},
            {0, 0},
            {0, 0},
},
        "Chad Muska", "Chad",
        {
            {"s2dSh01i.bmp", "Kamakazi Large", 0, 1, 1, 1, 0, 0},
            {"s2dSh08i.bmp", "Team XXL", 0, 2, 1, 1, 0, 0},
            {"s2dSh06i.bmp", "Team Large", 0, 2, 2, 1, 0, 0},
            {"s2dSh03i.bmp", "Kamakazi XL", 0, 2, 3, 3, 0, 0},
            {"s2dSh05i.bmp", "Large Red", 0, 3, 3, 3, 0, 0},
            {"s2dSh04i.bmp", "Team Small", 0, 4, 4, 3, 0, 0},
            {"s2dSh07i.bmp", "Team XL", 0, 4, 5, 4, 0, 0},
            {"s2dSh02i.bmp", "Kamakazi Medium", 0, 5, 5, 5, 0, 0},
},
        {4, 3, 8, 6, 4, 7, 5, 8, 3, 2, STYLE_STREET, StanceRegular},
        "s2face8.bmp", MuskaBio, 1, 0,
        -420, 0, -27, ChadLogoList,
},
    // Andrew Reynolds
    {
        {
            {"rynld2", "rynld_L"},
            {"rynld2b", "rynld2bL"},
            {0, 0},
            {0, 0},
},
        "Andrew Reynolds", "Andrew",
        {
            {"s2dBi01j.bmp", "Executioner", 0, 1, 1, 1, 0, 0},
            {"s2dBi02j.bmp", "Kosickutioner", 0, 2, 1, 1, 0, 0},
            {"s2dBi03j.bmp", "Monkey", 0, 2, 2, 1, 0, 0},
            {"s2dBi04j.bmp", "Razor", 0, 2, 3, 3, 0, 0},
            {"s2dBi05j.bmp", "Reaper", 0, 3, 3, 3, 0, 0},
            {"s2dBi07j.bmp", "Mummy", 0, 4, 4, 3, 0, 0},
            {"s2dBi08j.bmp", "Toy Logo", 0, 4, 5, 4, 0, 0},
            {"s2dBi06j.bmp", "Reaper 3", 0, 5, 5, 5, 0, 0},
},
        {4, 3, 8, 5, 5, 7, 4, 8, 4, 3, STYLE_STREET, StanceRegular},
        "s2face10.bmp", ReynoldsBio, 1, 0,
        -150, 0, -28, AndrewLogoList,
},
    // Geoff Rowley
    {
        {
            {"rowley2", "rowley_L"},
            {"rowley2b", "rowly2bL"},
            {0, 0},
            {0, 0},
},
        "Geoff Rowley", "Geoff",
        {
            {"s2dFl01k.bmp", "Pop Cat", 0, 1, 1, 1, 0, 0},
            {"s2dFl02k.bmp", "Smiley Face", 0, 2, 1, 1, 0, 0},
            {"s2dFl08k.bmp", "Direction", 0, 2, 2, 1, 0, 0},
            {"s2dFl04k.bmp", "Death Metal", 0, 2, 3, 3, 0, 0},
            {"s2dFl05k.bmp", "Modern", 0, 3, 3, 3, 0, 0},
            {"s2dFl06k.bmp", "Guilty As Charged", 0, 4, 4, 3, 0, 0},
            {"s2dFl07k.bmp", "New Wave", 0, 4, 5, 4, 0, 0},
            {"s2dFl03k.bmp", "Red Death", 0, 5, 5, 5, 0, 0},
},
        {6, 3, 6, 4, 5, 6, 4, 8, 7, 3, STYLE_STREET, StanceRegular},
        "s2face11.bmp", RowleyBio, 1, 0,
        -500, 0, -29, GeoffLogoList,
},
    // Elissa Steamer
    {
        {
            {"steam2", "steam2_L"},
            {"steam2b", "steam2bL"},
            {0, 0},
            {0, 0},
},
        "Elissa Steamer", "Elissa",
        {
            {"s2dTo01l.bmp", "Mon-Star", 0, 1, 1, 1, 0, 0},
            {"s2dTo02l.bmp", "Blood Stains", 0, 2, 1, 1, 0, 0},
            {"s2dTo03l.bmp", "Cry Wolf", 0, 2, 2, 1, 0, 0},
            {"s2dTo04l.bmp", "Poo Poo Head", 0, 2, 3, 3, 0, 0},
            {"s2dTo05l.bmp", "Pushing Up", 0, 3, 3, 3, 0, 0},
            {"s2dTo06l.bmp", "Tenth Try", 0, 4, 4, 3, 0, 0},
            {"s2dTo07l.bmp", "Dead Monster", 0, 4, 5, 4, 0, 0},
            {"s2dTo08l.bmp", "Skull", 0, 5, 5, 5, 0, 0},
},
        {6, 4, 5, 5, 5, 4, 5, 6, 5, 5, STYLE_STREET, StanceRegular},
        "s2face12.bmp", SteamerBio, 1, SKATER_WOMAN,
        -630, 1, -30, ElissaLogoList,
},
    // Jamie Thomas
    {
        {
            {"thomas2", "thomas_L"},
            {"thomas2b", "thoma2BL"},
            {0, 0},
            {0, 0},
},
        "Jamie Thomas", "Jamie",
        {
            {"s2dZe01m.bmp", "Power", 0, 1, 1, 1, 0, 0},
            {"s2dZe02m.bmp", "Wolves", 0, 2, 1, 1, 0, 0},
            {"s2dZe03m.bmp", "Overspray", 0, 2, 2, 1, 0, 0},
            {"s2dZe04m.bmp", "Red Bold", 0, 2, 3, 3, 0, 0},
            {"s2dZe05m.bmp", "Eagle", 0, 3, 3, 3, 0, 0},
            {"s2dZe06m.bmp", "Smith Grind", 0, 4, 4, 3, 0, 0},
            {"s2dZe07m.bmp", "American Zero", 0, 4, 5, 4, 0, 0},
            {"s2dZe08m.bmp", "American Punk", 0, 5, 5, 5, 0, 0},
},
        {4, 3, 7, 6, 4, 8, 4, 7, 4, 3, STYLE_STREET, StanceRegular},
        "s2face13.bmp", ThomasBio, 1, 0,
        60, 0, -31, JamieLogoList,
},
    // Custom Skater 1
    {
        {
            {"error", "error"},
            {"error", "error"},
            {0, 0},
            {0, 0},
},
        "Custom Skater 1", "Custom",
        {
            {"s2dCr01u.bmp", "A-Team A5", 0, 1, 1, 1, 0, 0},
            {"s2dCr02u.bmp", "B Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr03u.bmp", "Degrees", 0, 1, 1, 1, 0, 0},
            {"s2dCr04u.bmp", "Stencil Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr05u.bmp", "Multi-Start", 0, 1, 1, 1, 0, 0},
            {"s2dCr06u.bmp", "Jumbo Girl Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr07u.bmp", "Powell Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr08u.bmp", "Team Medium", 0, 1, 1, 1, 0, 0},
},
        {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, STYLE_STREET, StanceRegular},
        "s2face14.bmp", CustomBio, 1, SKATER_CUSTOM,
        -630, 0, -32, CustomLogoList,
},
    // Custom Skater 2
    {
        {
            {"error", "error"},
            {"error", "error"},
            {0, 0},
            {0, 0},
},
        "Custom Skater 2", "Custom",
        {
            {"s2dCr01u.bmp", "A-Team A5", 0, 1, 1, 1, 0, 0},
            {"s2dCr02u.bmp", "B Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr03u.bmp", "Degrees", 0, 1, 1, 1, 0, 0},
            {"s2dCr04u.bmp", "Stencil Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr05u.bmp", "Multi-Start", 0, 1, 1, 1, 0, 0},
            {"s2dCr06u.bmp", "Jumbo Girl Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr07u.bmp", "Powell Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr08u.bmp", "Large Red", 0, 1, 1, 1, 0, 0},
},
        {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, STYLE_STREET, StanceRegular},
        "s2face14.bmp", CustomBio, 1, SKATER_CUSTOM,
        -630, 0, -32, CustomLogoList,
},
    // Custom Skater 3
    {
        {
            {"error", "error"},
            {"error", "error"},
            {0, 0},
            {0, 0},
},
        "Custom Skater 3", "Custom",
        {
            {"s2dCr01u.bmp", "A-Team A5", 0, 1, 1, 1, 0, 0},
            {"s2dCr02u.bmp", "B Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr03u.bmp", "Degrees", 0, 1, 1, 1, 0, 0},
            {"s2dCr04u.bmp", "Stencil Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr05u.bmp", "Multi-Start", 0, 1, 1, 1, 0, 0},
            {"s2dCr06u.bmp", "Jumbo Girl Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr07u.bmp", "Powell Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr08u.bmp", "Large Red", 0, 1, 1, 1, 0, 0},
},
        {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, STYLE_STREET, StanceRegular},
        "s2face14.bmp", CustomBio, 1, SKATER_CUSTOM,
        -630, 0, -32, CustomLogoList,
},
    // Custom Skater 4
    {
        {
            {"error", "error"},
            {"error", "error"},
            {0, 0},
            {0, 0},
},
        "Custom Skater 4", "Custom",
        {
            {"s2dCr01u.bmp", "A-Team A5", 0, 1, 1, 1, 0, 0},
            {"s2dCr02u.bmp", "B Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr03u.bmp", "Degrees", 0, 1, 1, 1, 0, 0},
            {"s2dCr04u.bmp", "Stencil Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr05u.bmp", "Multi-Start", 0, 1, 1, 1, 0, 0},
            {"s2dCr06u.bmp", "Jumbo Girl Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr07u.bmp", "Powell Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr08u.bmp", "Large Red", 0, 1, 1, 1, 0, 0},
},
        {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, STYLE_STREET, StanceRegular},
        "s2face14.bmp", CustomBio, 1, SKATER_CUSTOM,
        -630, 0, -32, CustomLogoList,
},
    // Custom Skater 5
    {
        {
            {"error", "error"},
            {"error", "error"},
            {0, 0},
            {0, 0},
},
        "Custom Skater 5", "Custom",
        {
            {"s2dCr01u.bmp", "A-Team A5", 0, 1, 1, 1, 0, 0},
            {"s2dCr02u.bmp", "B Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr03u.bmp", "Degrees", 0, 1, 1, 1, 0, 0},
            {"s2dCr04u.bmp", "Stencil Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr05u.bmp", "Multi-Start", 0, 1, 1, 1, 0, 0},
            {"s2dCr06u.bmp", "Jumbo Girl Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr07u.bmp", "Powell Logo", 0, 1, 1, 1, 0, 0},
            {"s2dCr08u.bmp", "Large Red", 0, 1, 1, 1, 0, 0},
},
        {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, STYLE_STREET, StanceRegular},
        "s2face14.bmp", CustomBio, 1, SKATER_CUSTOM,
        -630, 0, -32, CustomLogoList,
},
    // Officer Dick
    {
        {
            {"secret1", "secre1_L"},
            {"secret1b", "secre1bL"},
            {0, 0},
            {0, 0},
},
        "Officer Dick", "Dick",
        {
            {"s2dDi01t.bmp", "Breakfast of Champions", 0, 1, 1, 1, 0, 0},
            {"s2dDi02t.bmp", "Sweetheart", 0, 2, 1, 1, 0, 0},
            {"s2dDi03t.bmp", "The Other Night Stick", 0, 2, 2, 1, 0, 0},
            {"s2dDi04t.bmp", "Dick's Wieners", 0, 2, 3, 3, 0, 0},
            {"s2dDi05t.bmp", "Search Warrant", 0, 3, 3, 3, 0, 0},
            {"s2dDi06t.bmp", "D.O.A.", 0, 4, 4, 3, 0, 0},
            {"s2dDi07t.bmp", "Code Red", 0, 4, 5, 4, 0, 0},
            {"s2dDi08t.bmp", "Chester", 0, 5, 5, 5, 0, 0},
},
        {6, 4, 5, 5, 5, 4, 5, 6, 5, 5, STYLE_STREET, StanceRegular},
        "s2face15.bmp", Secret1Bio, 0, SKATER_SECRET | SKATER_OFFICER_DICK,
        -450, 0, -33, Secret1LogoList,
},
    // Private Carrera
    {
        {
            {"secret2", "secre2_L"},
            {"secret2b", "secre2bL"},
            {0, 0},
            {0, 0},
},
        "Private Carrera", "Carrera",
        {
            {"s2dpv01v.bmp", "Stiff Competition", 0, 1, 1, 1, 0, 0},
            {"s2dpv02v.bmp", "JoyStick", 0, 2, 1, 1, 0, 0},
            {"s2dpv03v.bmp", "Balled", 0, 2, 2, 1, 0, 0},
            {"s2dpv04v.bmp", "Hard At Work", 0, 2, 3, 3, 0, 0},
            {"s2dpv05v.bmp", "On top of it", 0, 3, 3, 3, 0, 0},
            {"s2dpv06v.bmp", "Brass", 0, 4, 4, 3, 0, 0},
            {"s2dpv07v.bmp", "Slippery when Wet", 0, 4, 5, 4, 0, 0},
            {"s2dpv08v.bmp", "2 on 1", 0, 5, 5, 5, 0, 0},
},
        {6, 4, 5, 5, 5, 4, 5, 6, 5, 5, STYLE_STREET, StanceRegular},
        "s2face18.bmp", Secret2Bio, 0, SKATER_WOMAN | SKATER_SECRET | SKATER_PRIVATE_CARRERA,
        -420, 0, -34, Secret2LogoList,
},
    // Spider-Man
    {
        {
            {"secret3", "secre3_L"},
            {"secret3b", "secre3bL"},
            {"secret3c", "secre3cL"},
            {"secret3d", "secre3dL"},
},
        "Spider-Man", "Spidey",
        {
            {"s2dSP01s.bmp", "38 Years of Spidey", 0, 1, 1, 1, 0, 0},
            {"s2dSP02s.bmp", "Black Cat", 0, 2, 1, 1, 0, 0},
            {"s2dSP03s.bmp", "Rhino's Rampage", 0, 2, 2, 1, 0, 0},
            {"s2dSP04s.bmp", "Web Head", 0, 2, 3, 3, 0, 0},
            {"s2dSP05s.bmp", "Symbiotes", 0, 3, 3, 3, 0, 0},
            {"s2dSP06s.bmp", "Mary Jane", 0, 4, 4, 3, 0, 0},
            {"s2dSP07s.bmp", "Enter Venom", 0, 4, 5, 4, 0, 0},
            {"s2dSP08s.bmp", "Spidey Sense Tingling", 0, 5, 5, 5, 0, 0},
},
        {6, 4, 5, 5, 5, 4, 5, 6, 5, 5, STYLE_STREET, StanceRegular},
        "s2face16.bmp", SpiderManBio, 0, SKATER_SECRET | SKATER_BLOODLESS,
        270, 2, -35, SpiderManLogos,
},
};
// clang-format on

/**
 * Boards that only created skaters can ride, after the eight of their own: texture,
 * name, cost, ollie, speed, balance, two unused numbers.
 */
SBoard ExtraDecks[CustomBoardCount] = {
    {"s2dCr09u.bmp", "Transmissionator 2000", 0, 1, 1, 1, 0, 0},
    {"s2dCr10u.bmp", "Zero Team", 0, 1, 1, 1, 0, 0},
    {"s2dCr11u.bmp", "A-Team Team Deck", 0, 1, 1, 1, 0, 0},
    {"s2dCr12u.bmp", "Birdhouse Team Seal", 0, 2, 1, 1, 0, 0},
    {"s2dCr13u.bmp", "Team Silhouette", 0, 2, 1, 2, 0, 0},
    {"s2dCr14u.bmp", "17th/21st Lancers", 0, 2, 2, 2, 0, 0},
    {"s2dCr15u.bmp", "Flip New Wave", 0, 3, 2, 2, 0, 0},
    {"s2dCr16u.bmp", "Race", 0, 3, 3, 2, 0, 0},
    {"s2dCr17u.bmp", "Powell Logo 2", 0, 4, 3, 3, 0, 0},
    {"s2dCr18u.bmp", "Medium Shortys", 0, 4, 3, 4, 0, 0},
    {"s2dCr19u.bmp", "Monster", 0, 5, 4, 5, 0, 0},
    {"s2dCr20u.bmp", "Bloody Nose", 0, 5, 5, 5, 0, 0},
};

// clang-format off
/**
 * The levels, with their goals. The secret levels only have stand-ins. Each has, in this order:
 * - name, city, sound bank,
 * - whether it is a competition, an unused lock, the trigger file,
 * - scores for gold, silver and bronze, which only count in the competitions (the Hangar
 *   has those of its three score goals there), and the money for each medal,
 * - picture, movie, place on the map, picture of the goals,
 * - money and medals that open it, crowd, more room for polygons with one and with two
 *   players, two masks of the trick tips it leaves out, whether a screen shows the movie,
 * - place and angles from which the camera starts, first and last number of the gaps,
 * - ten goals: type, number (a score, a count or a checksum), text, money, description
 *   and short description,
 * - the lines said when the skater leaves the level.
 */
SLevel Levels[LevelStatsCount] = {
    // The Hangar
    {
        "The Hangar", "Mullet Falls MT", "hangar",
        0, 0, "SkHan_T",
        10000, 25000, 75000, 20000, 7000, 3000,
        "levna.bmp", -5, {2708, -25}, "s2levl07.bmp",
        0, 0, 0, {0, 0}, {0, 0}, -18,
        0, 0, 0, 0, 0, 0, 2700, 2799,
        {
            {GOAL_SCORE, 10000, 0, 100, "High Score - 10,000", 0},
            {GOAL_SCORE, 25000, 0, 200, "Pro Score - 25,000", 0},
            {GOAL_SCORE, 75000, 0, 500, "SICK Score! - 75,000", 0},
            {GOAL_LETTERS, 0, 0, 150, "Collect S-K-A-T-E", 0},
            {GOAL_TARGETS, 5, "BARRELS", 150, "Barrel Hunt", 0},
            {GOAL_ITEMS, 0xD0C4F2DA, "PILOT WINGS", 250, "Collect 5 Pilot Wings", 0},
            {GOAL_TRICK_GAPS, 0, "NOSEGRIND", 150, "Nosegrind Over The Pipe", 0},
            {GOAL_GAPS, 0, "Hangtime Gaps", 150, "Hit 3 Hangtime Gaps", 0},
            {GOAL_TAPE, 0, 0, 150, "Find The Secret Tape", 0},
            {GOAL_ALL_GOALS, 0, 0, 200, "100% Goals and Cash", 0},
},
        GenericOutOfBoundsText,
},
    // School II
    {
        "School II", "Southern Cali", "school2",
        0, 0, "SkSl2_T",
        0, 0, 0, 20000, 7000, 3000,
        "s2rend04.bmp", -7, {2668, -6}, "s2levl04.bmp",
        1000, 0, 0, {-20000, 0}, {0, 0}, -19,
        0, 0, 0, 0, 0, 0, 3300, 3599,
        {
            {GOAL_SCORE, 15000, 0, 200, "High Score - 15,000", 0},
            {GOAL_SCORE, 40000, 0, 350, "Pro Score - 40,000", 0},
            {GOAL_SCORE, 100000, 0, 500, "SICK Score! - 100,000", 0},
            {GOAL_LETTERS, 0, 0, 400, "Collect S-K-A-T-E", 0},
            {GOAL_TARGETS, 5, "School Bells", 500, "Wallride 5 Bells", 0},
            {GOAL_ITEMS, 0x12F6063F, "Hall Passes", 400, "Collect 5 Hall Passes", 0},
            {GOAL_TRICK_GAPS, 0, "Kickflip", 400, "Kickflip TC's Roof Gap", 0},
            {GOAL_GAPS, 0, "Roll Call Spots", 500, "Hit 3 Roll Call Spots", 0},
            {GOAL_TAPE, 0, 0, 500, "Find the Secret Tape", 0},
            {GOAL_ALL_GOALS, 0, 0, 500, "100% Goals and Cash", 0},
},
        GenericOutOfBoundsText,
},
    // Marseille
    {
        "Marseille", "France", "mar",
        1, 0, "SkMar_T",
        50000, 35000, 20000, 3500, 2500, 1000,
        "s2rend01.bmp", -8, {0, -21}, "s2levl01.bmp",
        3000, 0, 1, {0, 0}, {0, 0}, -20,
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
        MarseilleOutOfBoundsText,
},
    // NY City
    {
        "NY City", "New York", "ny",
        0, 0, "SkNY_T",
        0, 0, 0, 20000, 7000, 3000,
        "s2rend03.bmp", -9, {3238, -24}, "s2levl03.bmp",
        0, 1, 0, {-20000, -20000}, {0, 0}, -21,
        0, 0, 0, 0, 0, 0, 2400, 2499,
        {
            {GOAL_SCORE, 20000, 0, 250, "High Score - 20,000", 0},
            {GOAL_SCORE, 50000, 0, 500, "Pro Score - 50,000", 0},
            {GOAL_SCORE, 150000, 0, 1250, "SICK Score! - 150,000", 0},
            {GOAL_LETTERS, 0, 0, 700, "Collect S-K-A-T-E", 0},
            {GOAL_TARGETS, 3, "HYDRANTS", 500, "Ollie the Hydrants", 0},
            {GOAL_ITEMS, 0x41627C82, "SUBWAY TOKENS", 800, "5 Subway Tokens", 0},
            {GOAL_TRICK_GAPS, 0, "50-50", 800, "50-50 Joey's Sculpture", 0},
            {GOAL_GAPS, 0, 0, 1000, "Grind the Subway Rails", 0},
            {GOAL_TAPE, 0, 0, 1200, "Find The Secret Tape", 0},
            {GOAL_ALL_GOALS, 0, 0, 2000, "100% Goals and Cash", 0},
},
        NewYorkOutOfBoundsText,
},
    // Venice Beach
    {
        "Venice Beach", "California", "venice",
        0, 0, "SkVen_T",
        0, 0, 0, 0, 0, 0,
        "levna.bmp", -10, {2668, -6}, "s2levl06.bmp",
        15000, 0, 0, {0, 0}, {0, 0}, -22,
        0, 0, 0, 0, 0, 0, 3600, 3999,
        {
            {GOAL_SCORE, 40000, 0, 750, "High Score - 40,000", 0},
            {GOAL_SCORE, 100000, 0, 1500, "Pro Score - 100,000", 0},
            {GOAL_SCORE, 200000, 0, 3000, "SICK Score! - 200,000", 0},
            {GOAL_LETTERS, 0, 0, 1250, "Collect S-K-A-T-E", 0},
            {GOAL_TARGETS, 5, "Bums", 1500, "Ollie the Magic Bum 5x", 0},
            {GOAL_ITEMS, 0xA09E4E74, "Spray Cans", 1250, "Collect 5 Spray Cans", 0},
            {GOAL_TRICK_GAPS, 0, "Lipslide", 1000, "Lipslide Venice Ledge", 0},
            {GOAL_GAPS, 0, "High Tide Spots", 1500, "Hit 3 High Tide Spots", 0},
            {GOAL_TAPE, 0, 0, 1250, "Find the Secret Tape", 0},
            {GOAL_ALL_GOALS, 0, 0, 500, "100% Goals and Cash", 0},
},
        GenericOutOfBoundsText,
},
    // SkateStreet
    {
        "SkateStreet", "Ventura", "ss",
        1, 0, "SkSS_T",
        75000, 50000, 25000, 9000, 6000, 4000,
        "s2rend02.bmp", -11, {2638, -8}, "s2levl02.bmp",
        25000, 0, 1, {25000, 25000}, {0, 0}, -23,
        -59000, -4000, 18000, 0, 2048, 0, 2100, 2199,
        {
            {GOAL_SCORE, 25000, 0, 4000, "BRONZE MEDAL", 0},
            {GOAL_SCORE, 50000, 0, 15000, "SILVER MEDAL", 0},
            {GOAL_SCORE, 75000, 0, 19000, "GOLD MEDAL", 0},
            {GOAL_SCORE, 999999, 0, 1000, "Almost a Million!", 0},
            {GOAL_SCORE, 999999, 0, 1000, "Almost a Million!", 0},
            {GOAL_SCORE, 999999, 0, 1000, "Almost a Million!", 0},
            {GOAL_SCORE, 999999, 0, 1000, "Almost a Million!", 0},
            {GOAL_SCORE, 999999, 0, 1000, "Almost a Million!", 0},
            {GOAL_SCORE, 999999, 0, 1000, "Almost a Million!", 0},
            {GOAL_SCORE, 999999, 0, 1000, "Almost a Million!", 0},
},
        GenericOutOfBoundsText,
},
    // Philadelphia
    {
        "Philadelphia", "Pennsylvania", "philly",
        0, 0, "SkPh_T",
        0, 0, 0, 20000, 7000, 3000,
        "s2rend05.bmp", -12, {3148, -23}, "s2levl05.bmp",
        0, 2, 0, {-20000, 0}, {0, 0}, -24,
        0, 0, 0, 0, 0, 0, 2500, 2599,
        {
            {GOAL_SCORE, 50000, 0, 1000, "High Score - 50,000", 0},
            {GOAL_SCORE, 125000, 0, 2000, "Pro Score - 125,000", 0},
            {GOAL_SCORE, 250000, 0, 5000, "SICK Score! - 250,000", 0},
            {GOAL_LETTERS, 0, 0, 1500, "Collect S-K-A-T-E", 0},
            {GOAL_TARGETS, 1, "FOUNTAIN", 1500, "Drain the Fountain", 0},
            {GOAL_ITEMS, 0xF77A8605, "LIBERTY BELLS", 3000, "Collect 5 Bells", 0},
            {GOAL_TRICK_GAPS, 0, "Blunt", 2000, "Bluntslide the Awning", 0},
            {GOAL_GAPS, 0, 0, 2000, "Phillyside Lips", 0},
            {GOAL_TAPE, 0, 0, 2000, "Find The Secret Tape", 0},
            {GOAL_ALL_GOALS, 0, 0, 3000, "100% Goals and Cash", 0},
},
        PhillyOutOfBoundsText,
},
    // The Bullring
    {
        "The Bullring", "Mexico", "bullring",
        1, 0, "SkBul_T",
        100000, 65000, 30000, 30000, 20000, 12500,
        "levna.bmp", -13, {2732, -5}, "s2levl08.bmp",
        60000, 0, 1, {0, 0}, {0, 0}, -25,
        -4500, -3000, 4500, 256, 3072, 0, 4500, 4599,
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
        BullRingOutOfBoundsText,
},
    // Bonus1, the first secret level
    {
        "Bonus1", "Hawaii", "b1",
        0, 0, "SkB1_T",
        0, 0, 0, 20000, 7000, 3000,
        "levna.bmp", -14, {2278, 4}, "s2levl09.bmp",
        50000000, 0, 0, {0, 0}, {0, 0}, 0,
        0, 0, 0, 0, 0, 0, 1100, 1399,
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
        GenericOutOfBoundsText,
},
    // Skate Heaven
    {
        "Skate Heaven", " ", "heaven",
        0, 0, "SkHvn_T",
        0, 0, 0, 20000, 7000, 3000,
        "levna.bmp", -15, {3502, -34}, "s2levl00.bmp",
        50000000, 0, 0, {0, 0}, {0, 0}, 0,
        0, 0, 0, 0, 0, 0, 4000, 4099,
        {
            {GOAL_SCORE, 1000, 0, 1000, "High Score A", 0},
            {GOAL_SCORE, 2000, 0, 1001, "High Score B", 0},
            {GOAL_SCORE, 3000, 0, 1002, "High Score C", 0},
            {GOAL_SCORE, 4000, 0, 1003, "High Score D", 0},
            {GOAL_SCORE, 5000, 0, 1004, "High Score E", 0},
            {GOAL_SCORE, 6000, 0, 1005, "High Score F", 0},
            {GOAL_SCORE, 7000, 0, 1006, "High Score G", 0},
            {GOAL_SCORE, 8000, 0, 1007, "High Score H", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Ten Million!", 0},
            {GOAL_SCORE, 10000000, 0, 1000, "Ten Million!", 0},
},
        SkateHeavenOutOfBoundsText,
},
    // The park the player made
    {
        "Custom park name goes here       ", " ", "sked",
        0, 0, "",
        0, 0, 0, 0, 0, 0,
        "levna.bmp", -29, {2708, -25}, "s2levl10.bmp",
        0, 0, 0, {0, 0}, {0, 0}, 0,
        0, 0, 0, 0, 0, 0, 2700, 2799,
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
        CustomParkOutOfBoundsText,
},
    // The end of the list
    {
        "", "", "",
        0, 1, "",
        0, 0, 0, 0, 0, 0,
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
        0,
},
};
// clang-format on

/** Skater light of the parks built in the park editor. */
SLight Skater_DefaultLight = {
    {
        {0, ONE, 0},
        {0, -ONE, 0},
        {-3857, 0, 1380},
    },
    0,
    {
        {640, 2944, 320},
        {640, 2944, 320},
        {640, 2944, 320},
    },
    0,
    {2176, 2176, 2176},
};

/** Light of a level on Mars, which the game does not have. Nothing uses it. */
SLight Skater_MarsLight = {
    {
        {0, ONE, 0},
        {0, -ONE, 0},
        {-3857, 0, 1380},
    },
    0,
    {
        {192, 786, 3072},
        {192, 705, 2628},
        {192, 1088, 1992},
    },
    0,
    {1664, 1664, 1664},
};

// clang-format off
/**
 * Skater light of each level: the directions of three lights, how much red of each
 * light there is, then green and blue, and the color of the ambient light.
 */
SLight Skater_LevelLight[10] = {
    // The Hangar
    {{{0, ONE, 0}, {0, -ONE, 0}, {4017, 0, -799}}, 0,
     {{1764, 4864, 1536}, {1858, 4654, 1536}, {2048, 4444, 1536}}, 0,
     {1344, 1344, 1536}},
    // School II
    {{{0, ONE, 0}, {0, -ONE, 0}, {-2598, 0, 3166}}, 0,
     {{1600, 3219, 3904}, {1500, 3125, 3477}, {1400, 3328, 3477}}, 0,
     {1664, 1536, 1344}},
    // Marseille
    {{{0, ONE, 0}, {0, -ONE, 0}, {-3857, 0, 1380}}, 0,
     {{1664, 1034, 3648}, {1472, 869, 3112}, {1216, 1344, 2359}}, 0,
     {1664, 1664, 1664}},
    // NY City
    {{{0, ONE, 0}, {0, -ONE, 0}, {1189, 0, -3920}}, 0,
     {{1024, 4873, 1280}, {845, 4873, 1280}, {752, 5110, 1280}}, 0,
     {704, 704, 896}},
    // Venice Beach
    {{{0, ONE, 0}, {0, -ONE, 0}, {-3166, 0, 2598}}, 0,
     {{1063, 3728, 1946}, {1188, 3856, 1879}, {1408, 3950, 1818}}, 0,
     {1588, 1599, 1652}},
    // SkateStreet
    {{{0, ONE, 0}, {0, -ONE, 0}, {-1567, 0, 3784}}, 0,
     {{896, 4648, 1920}, {677, 4648, 1920}, {177, 5248, 1920}}, 0,
     {1396, 1396, 1536}},
    // Philadelphia
    {{{0, ONE, 0}, {0, -ONE, 0}, {ONE, 0, 0}}, 0,
     {{1024, 3712, 2816}, {1024, 3712, 2816}, {1024, 4096, 2816}}, 0,
     {2304, 2304, 2350}},
    // The Bullring
    {{{0, ONE, 0}, {0, -ONE, 0}, {-2896, 0, 2896}}, 0,
     {{2752, 4420, 4224}, {2065, 4298, 3736}, {1548, 4608, 4026}}, 0,
     {1984, 1984, 1984}},
    // Bonus1, the first secret level
    {{{0, ONE, 0}, {0, -ONE, 0}, {0, 0, ONE}}, 0,
     {{640, 2944, 320}, {640, 2944, 320}, {640, 2944, 320}}, 0,
     {2176, 2176, 2176}},
    // Skate Heaven
    {{{0, ONE, 0}, {0, -ONE, 0}, {3784, 0, 1567}}, 0,
     {{1408, 7940, 982}, {418, 7940, 1278}, {323, 8192, 1600}}, 0,
     {704, 704, 704}},
};
// clang-format on

/** How far each of the three lights and the ambient light of a level follow the floor's brightness, in percent. */
Sint32 DynamicLightEffect[10][4] = {
    {75, 60, 100, 10},  // The Hangar
    {25, 80, 100, 25},  // School II
    {100, 0, 0, 10},    // Marseille
    {0, 100, 0, 0},     // NY City
    {5, 10, 100, 50},   // Venice Beach
    {25, 100, 15, 10},  // SkateStreet
    {10, 100, 50, 75},  // Philadelphia
    {60, 50, 85, 70},   // The Bullring
    {100, 100, 75, 10}, // Bonus1, the first secret level
    {0, 100, 0, 5},     // Skate Heaven
};
