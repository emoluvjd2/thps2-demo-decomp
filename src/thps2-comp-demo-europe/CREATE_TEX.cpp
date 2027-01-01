// CREATE_TEX.cpp -- Create-a-skater texture specifications and their head,
// upper-body, and lower-body catalogs.

#include "TYPES.h"
#include "CREATE.h"

#include <STRINGS.H>

// Texture lists.  Each entry pairs a texture name with its front-end label,
// and each list ends with a null entry.

_SCreateTexList DefaultFace[3] = {
    {"fceskin2", "Buzz cut"},
    {"fceAsn_3", "Asian Guy"},
    {0, 0},
};

_SCreateTexList ShadowedFace[2] = {
    {"fceshdw1", "Cap on"},
    {0, 0},
};

_SCreateTexList BlackBald[3] = {
    {"fcebkbd1", "Bald"},
    {"fceafro1", "Short hair"},
    {0, 0},
};

_SCreateTexList CurlyHair[3] = {
    {"fcecrly2", "Curly Hair"},
    {"fceawig2", "Bleached Afro"},
    {0, 0},
};

_SCreateTexList HelmetTop[2] = {
    {"helmet_0", "Helmet"},
    {0, 0},
};

_SCreateTexList HelmetFace[2] = {
    {"fcehlmt1", "Chin Strap"},
    {0, 0},
};

_SCreateTexList CapTop[3] = {
    {"capbird0", "Bird Logo"},
    {"capskul0", "Skull Logo"},
    {0, 0},
};

_SCreateTexList BeanieTop[2] = {
    {"beanie_0", "Beanie"},
    {0, 0},
};

_SCreateTexList AfroFace[2] = {
    {"fceafro1", "Afro A"},
    {0, 0},
};

_SCreateTexList RastaFace[2] = {
    {"fcersta1", "Rasta"},
    {0, 0},
};

_SCreateTexList SkinFace[2] = {
    {"fcebald2", "Baldie"},
    {0, 0},
};

_SCreateTexList WhiteAfroFace[2] = {
    {"fceawig2", "White Fro"},
    {0, 0},
};

_SCreateTexList GilliganTop[2] = {
    {"GlgnHat0", "Gilligan"},
    {0, 0},
};

_SCreateTexList AsianFace[2] = {
    {"fceasn_3", "Asian Guy"},
    {0, 0},
};

_SCreateTexList SlickFace[2] = {
    {"fcestrt2", "Slick"},
    {0, 0},
};

_SCreateTexList GenericHand[2] = {
    {"handopn1", "Open hand"},
    {0, 0},
};

_SCreateTexList GenericShoe[2] = {
    {"handopn2", "Shoe A"},
    {0, 0},
};

_SCreateTexList DefaultChest[2] = {
    {"tshirt_0", "T Shirt"},
    {0, 0},
};

_SCreateTexList DefaultBicep[2] = {
    {"shtslve0", "T Shirt"},
    {0, 0},
};

_SCreateTexList DefaultForearm[2] = {
    {"forearm1", "Forearm"},
    {0, 0},
};

_SCreateTexList LongSleeveChest[2] = {
    {"btnshrt0", "Button Shirt"},
    {0, 0},
};

_SCreateTexList LongSleeveFullArm[2] = {
    {"lngslve0", "Long Sleeve 2"},
    {0, 0},
};

_SCreateTexList NoShirtChest[2] = {
    {"noshirt1", "Shirtless"},
    {0, 0},
};

_SCreateTexList NoShirtFullArm[2] = {
    {"barearm1", "Sleeveless"},
    {0, 0},
};

_SCreateTexList HoodyChest[2] = {
    {"hoody__0", "Hoody"},
    {0, 0},
};

_SCreateTexList HoodyFullArm[2] = {
    {"lngslve0", "Long Sleeve"},
    {0, 0},
};

_SCreateTexList TanktopChest[2] = {
    {"tanktop1", "John McLane"},
    {0, 0},
};

_SCreateTexList TanktopFullArm[2] = {
    {"barearm1", "Sleeveless"},
    {0, 0},
};

_SCreateTexList ElbowPadsChest[2] = {
    {"tshirt_0", "Elbow Pads"},
    {0, 0},
};

_SCreateTexList ElbowPadsBicep[2] = {
    {"shtslve0", "Short Sleeve"},
    {0, 0},
};

_SCreateTexList ElbowPadsForearm[2] = {
    {"elbwpad1", "Elbow Pads"},
    {0, 0},
};

_SCreateTexList DefaultThigh[3] = {
    {"shorts_0", "Shorts"},
    {"cgshort0", "Cargo Shorts"},
    {0, 0},
};

_SCreateTexList DefaultShin[5] = {
    {"shinnkd1", "No Socks"},
    {"shinsok1", "Ankle Socks"},
    {"shinhskw", "High Socks"},
    {"shinhsok", "Mervyns"},
    {0, 0},
};

_SCreateTexList LongPantsFullLeg[3] = {
    {"lngpant0", "Regular Pants"},
    {"cgpants0", "Cargo Pants"},
    {0, 0},
};

_SCreateTexList KneepadThigh[2] = {
    {"kneepad0", "Kneepads"},
    {0, 0},
};

_SCreateTexList KneepadShin[3] = {
    {"shinnkd1", "No socks"},
    {"shinsok1", "Ankle socks"},
    {0, 0},
};

_SCreateTexList BaggyPantsFullLeg[3] = {
    {"lngpant0", "Regular Pants"},
    {"cgpants0", "Cargo Pants"},
    {0, 0},
};

/**
 * Head geometry choices, ending with an unnamed entry. In this and the next two tables the columns are
 * the name of the geometry, its name in the menu, the default hue in degrees of the color circle, and
 * up to four texture lists.
 */
CCreateTexSpec HeadSpec[15] = {
    CCreateTexSpec("default", "Default", 0, DefaultFace, 0, 0, 0),
    CCreateTexSpec("caphelmet", "helmet", 0, HelmetFace, HelmetTop, 0, 0),
    CCreateTexSpec("capbackward", "cap back", 0, ShadowedFace, CapTop, 0, 0),
    CCreateTexSpec("capforward", "cap forward", 0, ShadowedFace, CapTop, 0, 0),
    CCreateTexSpec("capbeanie", "beanie", 0, ShadowedFace, BeanieTop, 0, 0),
    CCreateTexSpec("curlyhair", "curly", 0, CurlyHair, 0, 0, 0),
    CCreateTexSpec("afro", "afro guy", 0, AfroFace, 0, 0, 0),
    CCreateTexSpec("dreads", "rasta guy", 0, RastaFace, 0, 0, 0),
    CCreateTexSpec("skin", "skinhead", 0, SkinFace, 0, 0, 0),
    CCreateTexSpec("afrowhite", "whitefro", 0, WhiteAfroFace, 0, 0, 0),
    CCreateTexSpec("gilligan", "hey skipper", 0, ShadowedFace, GilliganTop, 0, 0),
    CCreateTexSpec("baldblack", "black bald", 0, BlackBald, 0, 0, 0),
    CCreateTexSpec("slick", "Slick", 0, SlickFace, 0, 0, 0),
    CCreateTexSpec("asian", "Asian Guy", 0, AsianFace, 0, 0, 0),
    CCreateTexSpec("", "", 0, 0, 0, 0, 0),
};

// clang-format off
/** Upper-body geometry choices, ending with an unnamed entry. */
CCreateTexSpec UpperBodySpec[7] = {
    CCreateTexSpec("default", "normal", 0,
                   DefaultChest, DefaultBicep, DefaultForearm, GenericHand),
    CCreateTexSpec("longsleve", "jacket", 0,
                   LongSleeveChest, LongSleeveFullArm, 0, GenericHand),
    CCreateTexSpec("noshirt", "nude", 0,
                   NoShirtChest, NoShirtFullArm, 0, GenericHand),
    CCreateTexSpec("hoody", "hood", 0,
                   HoodyChest, HoodyFullArm, 0, GenericHand),
    CCreateTexSpec("tanktop", "tank", 0,
                   TanktopChest, TanktopFullArm, 0, GenericHand),
    CCreateTexSpec("elbowpads", "pads", 120,
                   ElbowPadsChest, ElbowPadsBicep, ElbowPadsForearm, GenericHand),
    CCreateTexSpec("", "", 0, 0, 0, 0, 0),
};

/** Lower-body geometry choices, ending with an unnamed entry. */
CCreateTexSpec LowerBodySpec[5] = {
    CCreateTexSpec("default", "standard", 248,
                   DefaultThigh, DefaultShin, GenericShoe, 0),
    CCreateTexSpec("longpants", "slacks", 210,
                   LongPantsFullLeg, 0, GenericShoe, 0),
    CCreateTexSpec("kneepad", "pads", 140,
                   KneepadThigh, KneepadShin, GenericShoe, 0),
    CCreateTexSpec("baggypants", "baggy", 160,
                   BaggyPantsFullLeg, 0, GenericShoe, 0),
    CCreateTexSpec("", "", 0, 0, 0, 0, 0),
};
// clang-format on

/**
 * Initialize a create-a-skater texture specification.
 *
 * @param name Geometry name, copied into the specification.
 * @param frontEndName Label shown by the front end, copied into the specification.
 * @param hue Default palette hue.
 * @param list0 First texture-list choice.
 * @param list1 Second texture-list choice.
 * @param list2 Third texture-list choice.
 * @param list3 Fourth texture-list choice.
 */
CCreateTexSpec::CCreateTexSpec(char *name, char *frontEndName, Sint32 hue, _SCreateTexList *list0, _SCreateTexList *list1, _SCreateTexList *list2, _SCreateTexList *list3)
{
    strcpy(mGeometryName, name);
    strcpy(mFrontEndName, frontEndName);
    mpTextureList[0] = list0;
    mpTextureList[1] = list1;
    mpTextureList[2] = list2;
    mpTextureList[3] = list3;
    mDefaultHue = hue;
}

/**
 * Return the geometry name used by this specification.
 *
 * @return Mutable geometry-name storage owned by the specification.
 */
char *CCreateTexSpec::GetGeometryName()
{
    return mGeometryName;
}

/**
 * Return the front-end label used by this specification.
 *
 * @return Mutable front-end-name storage owned by the specification.
 */
char *CCreateTexSpec::GetFrontEndName()
{
    return mFrontEndName;
}

/**
 * Return one of the specification's four texture lists.
 *
 * @param i Texture-list slot in the range 0 through 3.
 * @return The selected texture list, or null when that slot is unused.
 */
_SCreateTexList *CCreateTexSpec::GetTextureList(Sint32 i)
{
    return mpTextureList[i];
}

/**
 * Return the default palette hue for this specification.
 *
 * @return Default hue value.
 */
Sint32 CCreateTexSpec::GetDefaultHue()
{
    return mDefaultHue;
}
