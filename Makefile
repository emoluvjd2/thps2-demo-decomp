# Build a game from its source and compare it with the original.
#
#   make                       list the games
#   make -j8 thps2-final       build this game
#   make -j8 all               build every game
#   make thps2-final-diff      build it and name what differs from the original
#   make thps2-final-clean     remove what the build made
#
# Each folder in src/ is one game, complete in itself. Its game.mk says how it is
# built. The tools come from toolchain/setup.sh, see README.md.

GAMES := $(patsubst src/%/game.mk,%,$(wildcard src/*/game.mk))

.PHONY: list all clean $(GAMES) $(GAMES:%=%-diff) $(GAMES:%=%-clean)

list:
	@echo "Choose a game, for example: make -j8 $(lastword $(GAMES))"
	@printf '  %s\n' $(GAMES) all

all: $(GAMES)
clean: $(GAMES:%=%-clean)

# $(call run,GAME,GOAL)
run = +@$(MAKE) --no-print-directory -f src/$(1)/game.mk $(2)

$(GAMES):
	$(call run,$@,compare)
$(GAMES:%=%-diff):
	$(call run,$(@:%-diff=%),diff)
$(GAMES:%=%-clean):
	$(call run,$(@:%-clean=%),clean)
