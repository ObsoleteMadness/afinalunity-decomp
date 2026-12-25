MODULE := engines/trek

MODULE_OBJS = \
	iso.o \
	metaengine.o \
	trek.o

# Include common rules
include $(srcdir)/rules.mk

# The game itself, compiled with its own options, and its headers: tools/build_scummvm.py sets both
OBJS += $(TREK_GAME_LIBRARY)
engines/trek/trek.o engines/trek/iso.o: CXXFLAGS += -I$(TREK_SOURCE)

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o

# A static engine has it already
ifneq ($(ENABLE_TREK), STATIC_PLUGIN)
DETECT_OBJS += $(MODULE)/iso.o
endif
