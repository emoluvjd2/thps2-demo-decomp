#ifndef REDBOOKSTATE_INC_H
#define REDBOOKSTATE_INC_H

// State of the music tracks, defined by REDBOOK.cpp.

/** Whether a track plays, so that the update must watch for its end. */
extern bool Redbook_XACheckSectorOnVSync;

/** Whether the drive is in the mode for XA playback. */
extern bool Redbook_XAModeSet;

#endif // REDBOOKSTATE_INC_H
