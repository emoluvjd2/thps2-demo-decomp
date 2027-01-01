# The Competition Demo of the European disc, SLED_030.48. "make thps2-comp-demo-europe" runs this.

TARGET := thps2-comp-demo-europe
GAME   := SLED_030.48

# Case-sensitive names, remove what nothing reaches, clear .bss, write a plain
# binary. M3DASM is kept whole: only the unit itself reaches one of its labels.
LINKFLAGS := /c /strip /z /p -nostripfile M3DASM -nostripfile

include tools/psx.mk
