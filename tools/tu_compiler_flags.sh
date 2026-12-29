#!/usr/bin/env bash

# The compiler profile of the recovered build, shared by every unit.
#
# The target was compiled with `-O2 -fno-exceptions -fno-rtti -fvtable-thunks`
# at a small-data threshold of 16, each setting measured per unit against the
# original objects:
#
#   -O2                   GCC's normal optimization, strength reduction
#                         included: `-fno-strength-reduce` changes no exact
#                         function.
#   -fno-exceptions       the objects carry no `_GLOBAL_.F.*` unwind tables.
#   -fno-rtti             the objects carry no typeinfo; natural vtables need
#                         the zero typeinfo prefix.
#   -fvtable-thunks       every compiler-emitted vtable and virtual dispatch
#                         uses the target's four-byte thunked slots.
#   weak emission and allocation null checks are the compiler's defaults:
#                         `-fno-weak` and `-fcheck-new` change no object.
#
# EGCS 1.1.1 always assumes that a structure store does not alias a scalar. The
# target needs that assumption. EGCS 1.1.2 made it optional
# (`-fstructure-noalias`), and 1.1.1 does not know the option.
THPS2_COMPILER_FLAGS='-O2 -fno-exceptions -fno-rtti -fvtable-thunks'

# The small-data threshold (`-G`, compiler and assembler alike): objects of at
# most 16 bytes are `$gp`-relative small data. A string literal of that size
# is small data too, but the compiler addresses it absolutely, as the target
# does; a named array of the same bytes would be `$gp`-relative.
THPS2_GP_SIZE='16'
