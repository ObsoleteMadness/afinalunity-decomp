/** @file trek.cpp
 *  @brief What the game gets from ScummVM (platform/win/host.h): the screen, the events, the mixer and the messages.
 *
 *  The game has one thread and never returns to the engine before it ends: whenever it looks at the clock, the mouse, the keyboard or the
 *  screen, it calls the functions below.  The options of the game's entry in scummvm.ini: `trek_speed`, `trek_script` and
 *  `trek_record`. */
#include "audio/audiostream.h"
#include "audio/decoders/raw.h"
#include "audio/mixer.h"
#include "common/config-manager.h"
#include "common/events.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/cursorman.h"
#include "graphics/surface.h"
#include "image/bmp.h"
#include "platform/shared/cd.h"
#include "platform/scummvm/trek_game.h"
#include "trek/iso.h"
#include "trek/trek.h"

enum { COLORS = 256, BLOCKS_AHEAD = 4 };

static uint32 colors[COLORS];
static Graphics::Surface *picture;
static Audio::QueuingAudioStream *sound;
static Audio::SoundHandle sound_handle;

/* ---- time and events ---- */

unsigned host_milliseconds(void) { return g_system->getMillis(true); }
void host_rest(void) { g_system->delayMillis(1); }

/** The PC's scan code of a key, or 0. */
static int scan_code(const Common::KeyState &key) {
	static const char *const ROWS[] = {"1234567890-=", "qwertyuiop[]", "asdfghjkl;'`", "\\zxcvbnm,./"};
	static const int FIRST[] = {0x02, 0x10, 0x1e, 0x2b};
	static const int KEYPAD[] = {0x52, 0x4f, 0x50, 0x51, 0x4b, 0x4c, 0x4d, 0x47, 0x48, 0x49};
	int code = key.keycode;
	if (code >= Common::KEYCODE_KP0 && code <= Common::KEYCODE_KP9) return KEYPAD[code - Common::KEYCODE_KP0];
	if (code >= Common::KEYCODE_F1 && code <= Common::KEYCODE_F10) return 0x3b + code - Common::KEYCODE_F1;
	switch (code) {
	case Common::KEYCODE_ESCAPE: return 0x01;
	case Common::KEYCODE_BACKSPACE: return 0x0e;
	case Common::KEYCODE_TAB: return 0x0f;
	case Common::KEYCODE_RETURN: case Common::KEYCODE_KP_ENTER: return 0x1c;
	case Common::KEYCODE_SPACE: return 0x39;
	case Common::KEYCODE_HOME: return 0x47;
	case Common::KEYCODE_UP: return 0x48;
	case Common::KEYCODE_PAGEUP: return 0x49;
	case Common::KEYCODE_KP_MINUS: return 0x4a;
	case Common::KEYCODE_LEFT: return 0x4b;
	case Common::KEYCODE_RIGHT: return 0x4d;
	case Common::KEYCODE_KP_PLUS: return 0x4e;
	case Common::KEYCODE_END: return 0x4f;
	case Common::KEYCODE_DOWN: return 0x50;
	case Common::KEYCODE_PAGEDOWN: return 0x51;
	case Common::KEYCODE_INSERT: return 0x52;
	case Common::KEYCODE_DELETE: case Common::KEYCODE_KP_PERIOD: return 0x53;
	case Common::KEYCODE_KP_MULTIPLY: return 0x37;
	case Common::KEYCODE_KP_DIVIDE: return 0x35;
	default: break;
	}
	for (int row = 0; row < 4; row++)
		for (int i = 0; ROWS[row][i]; i++) if (ROWS[row][i] == code) return FIRST[row] + i;
	return 0;
}

/** The shift keys are read from every key, so that one let go in another window does not stay down. */
static void set_shift(const Common::KeyState &key, bool down) {
	int shift = key.hasFlags(Common::KBD_SHIFT) || (down && (key.keycode == Common::KEYCODE_LSHIFT || key.keycode == Common::KEYCODE_RSHIFT));
	int ctrl = key.hasFlags(Common::KBD_CTRL), alt = key.hasFlags(Common::KBD_ALT);
	input_shift(SHIFT_LEFT, shift);
	input_shift(SHIFT_CONTROL, ctrl);
	input_shift(SHIFT_ALT, alt);
}

void host_read_messages(void) {
	Common::Event event;
	while (g_system->getEventManager()->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_KEYDOWN: case Common::EVENT_KEYUP:
			set_shift(event.kbd, event.type == Common::EVENT_KEYDOWN);
			input_key(scan_code(event.kbd), event.type == Common::EVENT_KEYDOWN);
			break;
		case Common::EVENT_MOUSEMOVE: input_mouse_move(event.mouse.x, event.mouse.y); break;
		case Common::EVENT_LBUTTONDOWN: case Common::EVENT_LBUTTONUP:
			input_mouse_button(0, event.type == Common::EVENT_LBUTTONDOWN, event.mouse.x, event.mouse.y);
			break;
		case Common::EVENT_RBUTTONDOWN: case Common::EVENT_RBUTTONUP:
			input_mouse_button(1, event.type == Common::EVENT_RBUTTONDOWN, event.mouse.x, event.mouse.y);
			break;
		case Common::EVENT_FOCUS_LOST: input_forget_keys(); break;
		default: break;
		}
	}
	if (Engine::shouldQuit()) trek_quit();
}

void host_move_mouse(int x, int y) { g_system->warpMouse(x, y); }

/* ---- the picture ---- */

static void show(void) {
	g_system->copyRectToScreen(picture->getPixels(), picture->pitch, 0, 0, PICTURE_WIDTH, PICTURE_HEIGHT);
	g_system->updateScreen();
}

void host_set_colors(const unsigned char *from) {
	for (int i = 0; i < COLORS; i++, from += 3) colors[i] = picture->format.RGBToColor(from[0], from[1], from[2]);
}
void host_show(const unsigned char *from) {
	for (int y = 0; y < PICTURE_HEIGHT; y++) {
		uint32 *to = (uint32 *)picture->getBasePtr(0, y);
		for (int x = 0; x < PICTURE_WIDTH; x++) *to++ = colors[*from++];
	}
	show();
}
/** The film's 320 x 200 pixels doubled, in the middle of the screen. */
void host_show_film(const unsigned char *pixels) {
	const int top = (PICTURE_HEIGHT - FILM_HEIGHT * 2) / 2;
	picture->fillRect(Common::Rect(PICTURE_WIDTH, PICTURE_HEIGHT), picture->format.RGBToColor(0, 0, 0));
	for (int y = 0; y < FILM_HEIGHT; y++) {
		uint32 *to = (uint32 *)picture->getBasePtr(0, top + y * 2);
		for (int x = 0; x < FILM_WIDTH; x++, pixels += 3, to += 2) to[0] = to[1] = picture->format.RGBToColor(pixels[2], pixels[1], pixels[0]);
		memcpy(picture->getBasePtr(0, top + y * 2 + 1), picture->getBasePtr(0, top + y * 2), PICTURE_WIDTH * sizeof(uint32));
	}
	show();
}

int host_save_picture(const char *name) {
	Common::DumpFile file;
	if (!file.open(Common::FSNode(Common::Path(name, Common::Path::kNativeSeparator))) || !Image::writeBMP(file, *picture)) {
		warning("%s was not written", name);
		return 0;
	}
	return 1;
}

/* ---- sound ---- */

int host_sound_open(void) {
	if (!g_system->getMixer()->isReady()) return 0;
	sound = Audio::makeQueuingAudioStream(SOUND_RATE, true);
	g_system->getMixer()->playStream(Audio::Mixer::kPlainSoundType, &sound_handle, sound, -1, Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO);
	return 1;
}
int host_sound_wants_block(void) { return sound && sound->numQueuedStreams() < BLOCKS_AHEAD; }
void host_sound_play(const short *samples) {
	const uint32 bytes = SOUND_FRAMES * 2 * sizeof(short);
	byte *copy = (byte *)malloc(bytes);
	memcpy(copy, samples, bytes);
	byte flags = Audio::FLAG_16BITS | Audio::FLAG_STEREO;
#ifdef SCUMM_LITTLE_ENDIAN
	flags |= Audio::FLAG_LITTLE_ENDIAN;
#endif
	sound->queueBuffer(copy, bytes, DisposeAfterUse::YES, flags);
}
void host_sound_close(void) {
	if (!sound) return;
	g_system->getMixer()->stopHandle(sound_handle);
	delete sound;
	sound = nullptr;
}

void host_message(const char *text) { warning("%s", text); }
void host_close(void) { host_sound_close(); }

/* ---- the CD's files ---- */

static Common::SearchSet *disc_files;                   /**< the game's directory, and the CD image in it */
static Common::Array<Common::SeekableReadStream *> open_files;
static Common::ArchiveMemberList found_files;

int cd_open(const char *name) {
	Common::SeekableReadStream *stream = disc_files->createReadStreamForMember(name);
	if (!stream) return -1;
	uint id = 0;
	while (id < open_files.size() && open_files[id]) id++;
	if (id == open_files.size()) open_files.push_back(nullptr);
	open_files[id] = stream;
	return id;
}
int cd_read(int file, void *to, unsigned bytes) { return open_files[file]->read(to, bytes); }
int cd_seek(int file, int offset, int from) {
	return open_files[file]->seek(offset, from) ? (int)open_files[file]->pos() : -1;
}
void cd_close(int file) {
	delete open_files[file];
	open_files[file] = nullptr;
}
int cd_size(const char *name) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(disc_files->createReadStreamForMember(name));
	return stream ? (int)stream->size() : -1;
}
void cd_list(const char *directory) {
	Common::ArchiveMemberList all;
	found_files.clear();
	disc_files->listMembers(all);
	for (const Common::ArchiveMemberPtr &file : all)
		if (!file->isDirectory() && file->getPathInArchive().equalsIgnoreCase(Common::Path(directory).appendComponent(file->getFileName()))) found_files.push_back(file);
}
int cd_next(char *name, unsigned bytes) {
	if (found_files.empty()) return 0;
	Common::strlcpy(name, found_files.front()->getFileName().c_str(), bytes);
	found_files.pop_front();
	return 1;
}

/* ---- the engine ---- */

namespace Trek {

Common::Error TrekEngine::run() {
	static bool started;
	if (started) return Common::Error(Common::kUnknownError, "This game can be started only once: please start ScummVM again");
	started = true;

	Common::FSNode game(ConfMan.getPath("path"));
	Common::FSNode saves(ConfMan.getPath("savepath").appendComponent("finalunity-" + ConfMan.getActiveDomainName()));
	Common::FSList files;
	if (!game.getChildren(files, Common::FSNode::kListFilesOnly)) return Common::kPathNotDirectory;
	disc_files = new Common::SearchSet();
	disc_files->addDirectory(game, 1, 4);           /* before the image: a loose file replaces the one on the CD */
	if (IsoArchive *disc = findDisc(files)) disc_files->add("disc", disc, 0);
	if (!saves.exists() && !saves.createDirectory()) return Common::kWritingFailed;

	Graphics::PixelFormat format(4, 8, 8, 8, 8, 24, 16, 8, 0);
	initGraphics(PICTURE_WIDTH, PICTURE_HEIGHT, &format);
	if (g_system->getScreenFormat() != format) return Common::kUnsupportedColorMode;
	CursorMan.showMouse(false);             /* the game draws its own pointer */
	picture = new Graphics::Surface();
	picture->create(PICTURE_WIDTH, PICTURE_HEIGHT, format);

	Common::String save_path = saves.getPath().toString(Common::Path::kNativeSeparator);
	Common::String script = ConfMan.hasKey("trek_script") ? ConfMan.get("trek_script") : "", record = ConfMan.hasKey("trek_record") ? ConfMan.get("trek_record") : "";
	int code = trek_run(save_path.c_str(), ConfMan.hasKey("trek_speed") ? ConfMan.getInt("trek_speed") : 1,
	                    script.empty() ? nullptr : script.c_str(), record.empty() ? nullptr : record.c_str());
	host_close();
	for (Common::SeekableReadStream *file : open_files) delete file;
	open_files.clear();
	found_files.clear();
	delete disc_files;
	disc_files = nullptr;
	picture->free();
	delete picture;
	picture = nullptr;
	if (*trek_error()) return Common::Error(Common::kUnknownError, trek_error());
	if (code != 0) return Common::Error(Common::kUnknownError, Common::String::format("exit code %d", code));
	return Common::kNoError;
}

} // End of namespace Trek
