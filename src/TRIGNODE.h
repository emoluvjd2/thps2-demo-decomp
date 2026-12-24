#ifndef TRIGNODE_INC_H
#define TRIGNODE_INC_H

#include "TYPES.h"

/**
 * Node identifiers in the trigger stream. Rail_CreateRails resets both rail
 * tags to RailNode before assigning the nodes to individual rails.
 */
enum TriggerNodeType {
    ObjectNode = 1,
    PowerUpNode = 5,
    CommandPointNode = 6,
    SeedableObjectNode = 7,
    RestartTriggerNode = 8,
    RailNode = 10,
    AssignedRailNode = 11,
    TrickObjectNode = 12,
    CameraPointNode = 13,
    AlternateTrickObjectNode = 14,
    EndNode = 0xFF,
    LightNode = 500,
    TriggeredLightNode = 501
};

/** In these trigger records, links follow the node type and link count. */
enum {
    NodeHeaderWords = 2,
    AngleWords = 3
};

/**
 * Return the item checksum following a trick object's links. The trigger
 * stream aligns the checksum to a whole word even for an odd link count.
 */
static inline Uint32 Trig_TrickObjectChecksum(const Uint16 *node)
{
    const Uint16 *payload = node;
    payload += node[1] + NodeHeaderWords;
    if ((Uint32)payload & (sizeof(Uint32) - 1))
        payload++;
    return *(const Uint32 *)payload;
}

#endif // TRIGNODE_INC_H
