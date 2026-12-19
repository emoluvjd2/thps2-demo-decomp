#ifndef BODYLISTS_INC_H
#define BODYLISTS_INC_H

struct CBody;

/** Head of the active background-object list, defined by BACKGRND.cpp. */
extern CBody *BackgroundList;

/** Head of the active environmental-object list, defined by OB.cpp. */
extern CBody *EnvironmentalObjectList;

/** Head of the suspended environmental-object list, defined by OB.cpp. */
extern CBody *SuspendedList;

#endif // BODYLISTS_INC_H
