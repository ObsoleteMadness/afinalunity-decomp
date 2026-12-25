/** @file detection.cpp
 *  @brief How ScummVM recognises the player's copy of the game: by sttng.zip (and its directory file, which
 *  the disc of June 1995 does not have), in a directory or in a CD image. */
#include "base/plugins.h"
#include "common/md5.h"
#include "common/stream.h"
#include "engines/advancedDetector.h"
#include "trek/iso.h"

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
	{
		"finalunity",
		"CD 1.01, June 1995",
		AD_ENTRY1s("sttng.zip", "a7b4f6d6b3526dffb0474d4583412d13", 653379061),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_CD,
		GUIO1(GUIO_NOMIDI)
	},
	AD_TABLE_END_MARKER
};

/** Any other edition with this file. */
static const ADGameDescription OTHER_EDITION = {
	"finalunity", "Unknown edition", AD_ENTRY1(nullptr, nullptr), Common::UNK_LANG, Common::kPlatformDOS, ADGF_CD, GUIO1(GUIO_NOMIDI)
};

/** Whether a CD image holds the files of a description. */
static bool matches(const Trek::IsoArchive &disc, const ADGameDescription &game, uint md5_bytes) {
	for (const ADGameFileDescription *file = game.filesDescriptions; file->fileName; file++) {
		Common::ScopedPtr<Common::SeekableReadStream> stream(disc.createReadStreamForMember(file->fileName));
		if (!stream || stream->size() != file->fileSize || Common::computeStreamMD5AsString(*stream, md5_bytes) != file->md5) return false;
	}
	return true;
}

class TrekMetaEngineDetection : public AdvancedMetaEngineDetection<ADGameDescription> {
public:
	TrekMetaEngineDetection() : AdvancedMetaEngineDetection(DESCRIPTIONS, GAMES) {}

	const char *getName() const override { return "trek"; }
	const char *getEngineName() const override { return "Star Trek: The Next Generation - A Final Unity"; }
	const char *getOriginalCopyright() const override { return "A Final Unity (C) 1995 Spectrum HoloByte, Inc."; }

	ADDetectedGame fallbackDetect(const FileMap &files, const Common::FSList &list, ADDetectedGameExtraInfo **extra) const override {
		if (files.contains("sttng.zip")) return ADDetectedGame(&OTHER_EDITION);
		Common::ScopedPtr<Trek::IsoArchive> disc(Trek::findDisc(list));
		if (!disc) return ADDetectedGame();
		if (extra) {                                    /* a name for the launcher's list without "-fallback" */
			*extra = new ADDetectedGameExtraInfo();
			(*extra)->targetID = GAMES[0].gameId;
		}
		for (const ADGameDescription *game = DESCRIPTIONS; game->gameId; game++) if (matches(*disc, *game, _md5Bytes)) return ADDetectedGame(game);
		return ADDetectedGame(&OTHER_EDITION);
	}
};

REGISTER_PLUGIN_STATIC(TREK_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, TrekMetaEngineDetection);
