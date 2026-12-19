// Shared declarations for OB.cpp's linked-body services.

#ifndef OB_INC_H
#define OB_INC_H

struct CBody;

/** Unsuspend every suspended body within SuspendDistance of a skater. */
void Ob_MaybeUnSuspendOrCull(void);

/** Clear transient input flags for every body in a linked list. */
void Ob_ClearInputFlags(CBody *pBody);

/** Run distance-aware AI for every body in a linked list. */
void Ob_AI(CBody **ppBody);

/** Run the lightweight AI path for every body in a linked list. */
void Ob_QuickAI(CBody **ppBody);

#endif // OB_INC_H
