/** @file metaengine.cpp
 *  @brief Creates the engine for a game that detection.cpp has found. */
#include "base/plugins.h"
#include "engines/advancedDetector.h"
#include "trek/trek.h"

class TrekMetaEngine : public AdvancedMetaEngine<ADGameDescription> {
	const char *getName() const override { return "trek"; }
	bool hasFeature(MetaEngineFeature) const override { return false; }
	Common::Error createInstance(OSystem *system, Engine **engine, const ADGameDescription *) const override {
		*engine = new Trek::TrekEngine(system);
		return Common::kNoError;
	}
};

#if PLUGIN_ENABLED_DYNAMIC(TREK)
	REGISTER_PLUGIN_DYNAMIC(TREK, PLUGIN_TYPE_ENGINE, TrekMetaEngine);
#else
	REGISTER_PLUGIN_STATIC(TREK, PLUGIN_TYPE_ENGINE, TrekMetaEngine);
#endif
