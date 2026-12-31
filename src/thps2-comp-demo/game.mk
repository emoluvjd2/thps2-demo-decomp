# The Competition Demo, SLUS_900.86. "make thps2-comp-demo" runs this.

TARGET := thps2-comp-demo
GAME   := SLUS_900.86

# Case-sensitive names, remove what nothing reaches, clear .bss, write a plain
# binary. M3DASM is kept whole: only the unit itself reaches one of its labels.
LINKFLAGS := /c /strip /z /p -nostripfile M3DASM -nostripfile

include tools/psx.mk
