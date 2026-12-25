/** @file iso.cpp
 *  @brief A CD image as an archive of ScummVM; platform/shared/iso9660.h reads its directories. */
#include "common/substream.h"
#include "platform/shared/iso9660.h"
#include "trek/iso.h"

namespace Trek {

/** What the functions for iso_list get. */
struct IsoArchive::Reading { Common::SeekableReadStream *stream; FileMap *files; };

int IsoArchive::read(void *context, unsigned at, void *to, unsigned bytes) {
	Common::SeekableReadStream *stream = ((Reading *)context)->stream;
	return stream->seek(at) && stream->read(to, bytes) == bytes;
}

void IsoArchive::found(void *context, const char *path, unsigned begin, unsigned bytes) {
	const Reading *reading = (const Reading *)context;
	Extent extent = {begin, bytes};
	if ((int64)begin + bytes <= reading->stream->size()) (*reading->files)[path] = extent;      /* else the image is cut off */
}

IsoArchive::IsoArchive(const Common::FSNode &node) : _image(node) {
	Common::ScopedPtr<Common::SeekableReadStream> image(node.createReadStream());
	Reading reading = {image.get(), &_files};
	if (image) iso_list(read, found, &reading);
}

int IsoArchive::listMembers(Common::ArchiveMemberList &list) const {
	for (const auto &file : _files) list.push_back(Common::ArchiveMemberPtr(new Common::GenericArchiveMember(file._key, *this)));
	return _files.size();
}

const Common::ArchiveMemberPtr IsoArchive::getMember(const Common::Path &path) const {
	return hasFile(path) ? Common::ArchiveMemberPtr(new Common::GenericArchiveMember(path, *this)) : Common::ArchiveMemberPtr();
}

Common::SeekableReadStream *IsoArchive::createReadStreamForMember(const Common::Path &path) const {
	FileMap::const_iterator file = _files.find(path);
	if (file == _files.end()) return nullptr;
	Common::SeekableReadStream *image = _image.createReadStream();
	if (!image) return nullptr;
	return new Common::SeekableSubReadStream(image, file->_value.begin, file->_value.begin + file->_value.size, DisposeAfterUse::YES);
}

IsoArchive *findDisc(const Common::FSList &files) {
	for (const Common::FSNode &file : files) {
		if (file.isDirectory() || !file.getName().hasSuffixIgnoreCase(".iso")) continue;
		IsoArchive *disc = new IsoArchive(file);
		if (disc->hasFile("sttng.zip")) return disc;
		delete disc;
	}
	return nullptr;
}

} // End of namespace Trek
