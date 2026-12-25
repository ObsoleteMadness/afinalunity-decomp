/** @file detection.cpp
 *  @brief How ScummVM recognises the player's copy of the game: by sttng.zip and its directory file. */
#include "base/plugins.h"
#include "engines/advancedDetector.h"

static const PlainGameDescriptor GAMES[] = {
	{"finalunity", "Star Trek: The Next Generation - A Final Unity"},
	{nullptr, nullptr}
};

static const ADGameDescription DESCRIPTIONS[] = {
	{
		"finalunity",
		"CD 1.01a",
		AD_ENTRY2s("sttng.zip", "967ea385b2903a049157ce4dfaaff795", 476462541,
		           "sttng.dir", "f49ccca0bf7393484e045db5ddcd3814", 848594),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_CD,
		GUIO1(GUIO_NOMIDI)
	},
	AD_TABLE_END_MARKER
};

/** Any other edition with these two files. */
static const ADGameDescription OTHER_EDITION = {
	"finalunity", "Unknown edition", AD_ENTRY1(nullptr, nullptr), Common::UNK_LANG, Common::kPlatformDOS, ADGF_CD, GUIO1(GUIO_NOMIDI)
};

class TrekMetaEngineDetection : public AdvancedMetaEngineDetection<ADGameDescription> {
public:
	TrekMetaEngineDetection() : AdvancedMetaEngineDetection(DESCRIPTIONS, GAMES) {}

	const char *getName() const override { return "trek"; }
	const char *getEngineName() const override { return "Star Trek: The Next Generation - A Final Unity"; }
	const char *getOriginalCopyright() const override { return "A Final Unity (C) 1995 Spectrum HoloByte, Inc."; }

	ADDetectedGame fallbackDetect(const FileMap &files, const Common::FSList &, ADDetectedGameExtraInfo **) const override {
		if (files.contains("sttng.zip") && files.contains("sttng.dir")) return ADDetectedGame(&OTHER_EDITION);
		return ADDetectedGame();
	}
};

REGISTER_PLUGIN_STATIC(TREK_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, TrekMetaEngineDetection);
