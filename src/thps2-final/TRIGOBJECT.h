#ifndef TRIGOBJECT_INC_H
#define TRIGOBJECT_INC_H

/** Object type stored after the trigger node type and copied to CItem::mType. */
enum TriggerObjectType { SCRIPTONLYBADDY = 203, PLATFORM = 402 };

/** Script subtype codes for the traffic cars and for the bull and the gull, which move as cars do. */
enum ECarType {
    CAR_TAXI = 0xD5,
    CAR_POLICE = 0xD6,
    CAR_BUS = 0xD7,
    CAR_CABLE = 0xD8,
    CAR_KART = 0xD9,
    CAR_MAR = 0xDA,
    CAR_BUL = 0xDB,
    CAR_GULL = 0xDC,
};

#endif // TRIGOBJECT_INC_H
