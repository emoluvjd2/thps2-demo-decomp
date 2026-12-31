// Loads the textures of a built skater while the editor runs.
#ifndef CUSTOMSKATERSPOOLER_INC_H
#define CUSTOMSKATERSPOOLER_INC_H

#include "TYPES.h"
#include "CCLASS.h"

class CustomSkater;

/** One texture waiting to be loaded. */
struct SPOOLER_ENTRY
{
    /** The texture that is replaced. */
    Uint32 Checksum;
    char Filename[16];
    Sint32 SpoolID;
    Sint32 TexPart;
    bool Free;
    Sint32 LogoFlag;
    Sint32 SetID;
};

/** A queue of textures that are loaded one after the other. */
class CustomSkaterSpooler : public CClass
{
public:
    /** Start with an empty queue. */
    CustomSkaterSpooler();
    /** Destroy the queue. */
    virtual ~CustomSkaterSpooler();
    /** Forget every texture. */
    void Reset();
    /** Load the next texture for a skater; return whether the last one has just arrived. The skin tone is not used. */
    bool Update(Sint32 skinTone, CustomSkater *skater);
    /** Ask for a texture in place of another. */
    void Add(Uint32 checksum, char *name, Sint32 part, Sint32 texture_set, Sint32 has_logo);

private:
    enum { QueueSize = 32, QueueFull = -1 };

    /** Move the waiting textures to the front of the queue. */
    void close_gaps();
    /** Return the number of waiting textures, or QueueFull. */
    Sint32 num_waiting();

    bool mCurrentlySpooling;
    SPOOLER_ENTRY mSpoolerEntry[QueueSize];
    SPOOLER_ENTRY mCurrentSpoolerEntry;
};

#endif // CUSTOMSKATERSPOOLER_INC_H
