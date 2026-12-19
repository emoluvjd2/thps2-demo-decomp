#ifndef TRIGOBJECT_INC_H
#define TRIGOBJECT_INC_H

/** Object type stored after the trigger node type and copied to CItem::mType. */
enum TriggerObjectType {
    ScriptOnlyObjectType = 203,
    PlatformObjectType = 402
};

/** Script subtype codes for the six traffic-car assets. */
enum ECarType {
    CAR_TYPE_TAXI = 0xD5,
    CAR_TYPE_POLICE = 0xD6,
    CAR_TYPE_VAN = 0xD7,
    CAR_TYPE_CABLE = 0xD8,
    CAR_TYPE_KART = 0xD9,
    CAR_TYPE_MAR = 0xDA,
};

#endif // TRIGOBJECT_INC_H
