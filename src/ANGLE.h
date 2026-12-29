#ifndef THPS2_ANGLE_H
#define THPS2_ANGLE_H

/**
 * Angles have 4096 steps to a turn, as in the SDK's sine table and ratan2.
 * The mask wraps an angle to one turn.
 */
enum
{
    FullTurn = 4096,
    HalfTurn = FullTurn / 2,
    QuarterTurn = FullTurn / 4,
    EighthTurn = FullTurn / 8,
    AngleMask = FullTurn - 1
};

#endif // THPS2_ANGLE_H
