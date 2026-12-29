#ifndef TRIGNODE_INC_H
#define TRIGNODE_INC_H

#include "TYPES.h"

/** Stands for no node. */
enum { NO_NODE = 0xFFFF };

/**
 * Kinds of nodes in the trigger file. Rail_CreateRails resets both rail kinds to RAILPOINT
 * before it gives the nodes to individual rails. CRATE and BARREL nodes stand for models of
 * the level, and TRICKOB and GOALOB nodes for those that tricks are done on. The command lists
 * of the AUTOEXEC nodes run when the level is loaded; with two players those of the AUTOEXEC2
 * nodes run instead, if there are any. POINT, SCRIPTPOINT and CAMERAPATH nodes have links and
 * a place, and nothing else is done with them.
 */
enum TriggerNodeType {
    BADDY = 1,
    CRATE = 2,
    POINT = 3,
    AUTOEXEC = 4,
    POWRUP = 5,
    COMMANDPOINT = 6,
    SEEDABLEBADDY = 7,
    RESTART = 8,
    BARREL = 9,
    RAILPOINT = 10,
    RAILDEF = 11,
    TRICKOB = 12,
    CAMPT = 13,
    GOALOB = 14,
    AUTOEXEC2 = 15,
    TERMINATOR = 0xFF,
    LIGHT = 500,
    OFFLIGHT = 501,
    SCRIPTPOINT = 1000,
    CAMERAPATH = 1001
};

/** Words of a node before its links (the node type and the number of links), and of a rotation. */
enum {
    NodeHeaderWords = 2,
    AngleWords = 3
};

#endif // TRIGNODE_INC_H
