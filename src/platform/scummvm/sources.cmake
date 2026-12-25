# What the engine takes of platform/shared, and its own side of the game's library.  Read by src/CMakeLists.txt.
file(GLOB TREK_OWN_SOURCES CONFIGURE_DEPENDS platform/shared/one_thread/*.cpp platform/scummvm/*.cpp)
list(FILTER TREK_PLATFORM_SOURCES EXCLUDE REGEX "/image\\.cpp$")        # ScummVM's archives read the CD
