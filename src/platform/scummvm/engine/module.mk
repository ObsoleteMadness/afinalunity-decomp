MODULE := engines/trek

MODULE_OBJS = \
	metaengine.o \
	trek.o

# Include common rules
include $(srcdir)/rules.mk

# The game itself, compiled with its own options, and its headers: tools/build_scummvm.py sets both
OBJS += $(TREK_GAME_LIBRARY)
engines/trek/trek.o: CXXFLAGS += -I$(TREK_SOURCE)

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
