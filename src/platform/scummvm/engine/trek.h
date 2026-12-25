/** @file trek.h
 *  @brief The ScummVM engine around the game's own code (platform/scummvm/trek_game.h). */
#ifndef TREK_ENGINE_H
#define TREK_ENGINE_H
#include "engines/engine.h"

namespace Trek {

class TrekEngine : public Engine {
public:
	TrekEngine(OSystem *system) : Engine(system) {}
	Common::Error run() override;
	/** The game cannot be started twice in one program, so there is no way back to the launcher.  It has its own menu for saved games. */
	bool hasFeature(EngineFeature) const override { return false; }
};

} // End of namespace Trek

#endif
