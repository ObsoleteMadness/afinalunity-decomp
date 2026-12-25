/** @file iso.h
 *  @brief A CD image (ISO 9660, platform/shared/iso9660.h) as one of ScummVM's archives.  ScummVM itself reads zip, ARJ and other archives, but no CD images. */
#ifndef TREK_ENGINE_ISO_H
#define TREK_ENGINE_ISO_H
#include "common/archive.h"
#include "common/fs.h"
#include "common/hashmap.h"

namespace Trek {

class IsoArchive : public Common::Archive {
public:
	explicit IsoArchive(const Common::FSNode &image);
	bool hasFile(const Common::Path &path) const override { return _files.contains(path); }
	int listMembers(Common::ArchiveMemberList &list) const override;
	const Common::ArchiveMemberPtr getMember(const Common::Path &path) const override;
	/** Each stream reads the image on its own, so any number of files can be open. */
	Common::SeekableReadStream *createReadStreamForMember(const Common::Path &path) const override;

private:
	struct Extent { uint32 begin, size; };
	typedef Common::HashMap<Common::Path, Extent, Common::Path::IgnoreCase_Hash, Common::Path::IgnoreCase_EqualTo> FileMap;

	struct Reading;

	static int read(void *context, unsigned at, void *to, unsigned bytes);
	static void found(void *context, const char *path, unsigned begin, unsigned bytes);

	Common::FSNode _image;
	FileMap _files;
};

/** The first CD image with the game among a directory's files, or null. */
IsoArchive *findDisc(const Common::FSList &files);

} // End of namespace Trek

#endif
