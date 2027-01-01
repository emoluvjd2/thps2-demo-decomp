# The Competition Demo of the Australian disc, SLED_028.79. "make thps2-comp-demo-australia" runs this.

TARGET := thps2-comp-demo-australia
GAME   := SLED_028.79

# Case-sensitive names, remove what nothing reaches, clear .bss, write a plain
# binary. M3DASM is kept whole: only the unit itself reaches one of its labels.
LINKFLAGS := /c /strip /z /p -nostripfile M3DASM -nostripfile

include tools/psx.mk
