// MISCTOOLS.cpp -- The Slider class's virtual table and destructor, with a
// local copy of CClass's destructor
// Object: MiscTools.obj, text 0x8005AC58-0x8005ACB8

#include "globals.h"
#include "CCLASS.h"

/**
 * Value moving between two end states: position X and velocity V, the end
 * positions X0/X1 and velocities V0/V1, acceleration terms A0 and DerivA, and
 * time T out of TMax.
 */
struct Slider : CClass {
    int X;
    int V;
    int X0;
    int X1;
    int V0;
    int V1;
    int A0;
    int DerivA;
    int T;
    int TMax;

    /** Release the slider through the CClass allocator. */
    ~Slider();
};

/**
 * All of the slider's state is stored inline.
 *
 * Address:   0x8005AC58
 * Slider::~Slider()
 */
Slider::~Slider()
{
}
