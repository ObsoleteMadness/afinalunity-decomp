# The SDL build of the game: Windows, Linux, macOS and whatever else SDL 3 runs on.
#
#   cmake -S src -B  build/sdl/linux && cmake --build build/sdl/linux        (or: python tools/build_trek_sdl.py)
#   trek [GAME DIRECTORY] [--save DIRECTORY]                                 the directory of the game's CD
#
# The MS-DOS build does not use this file: it is made with Watcom (tools/build_trek_dos.py).
cmake_minimum_required(VERSION 3.21)
project(trek C CXX)

option(TREK_SANITIZE "Check every memory access (AddressSanitizer and UndefinedBehaviorSanitizer)" OFF)
option(TREK_STATIC_SDL "Build SDL 3 from its source into the program, which then needs no other file (the releases)" OFF)
option(TREK_SCUMMVM "Only the game as a library for the ScummVM engine of platform/scummvm (tools/build_scummvm.py)" OFF)
set(TREK_SDL3_VERSION 3.4.22)
set(TREK_SDL3_SHA256 60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  message(FATAL_ERROR "The game's memory layout needs the options of GCC or Clang (-fpack-struct, -fshort-enums)")
endif()

if(EMSCRIPTEN)
  set(SDL_PTHREADS ON CACHE BOOL "" FORCE)
  set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -pthread")
endif()
# The installed SDL 3, or else its source.
if(TREK_SCUMMVM)
  set(SDL3_FOUND ON)            # not needed
elseif(TREK_STATIC_SDL)
  set(SDL_SHARED OFF)
  set(SDL_STATIC ON)
else()
  find_package(SDL3 CONFIG QUIET)
endif()
if(NOT SDL3_FOUND)
  include(FetchContent)
  set(SDL_TESTS OFF)
  set(SDL_EXAMPLES OFF)
  FetchContent_Declare(SDL3
    URL https://github.com/libsdl-org/SDL/releases/download/release-${TREK_SDL3_VERSION}/SDL3-${TREK_SDL3_VERSION}.tar.gz
    URL_HASH SHA256=${TREK_SDL3_SHA256})
  FetchContent_MakeAvailable(SDL3)
endif()

# The game, its 3D library and libraries.  platform/dos is the MS-DOS platform layer, but four of its files are the game's own code.
file(GLOB_RECURSE TREK_SOURCES CONFIGURE_DEPENDS *.c *.cpp)
list(FILTER TREK_SOURCES EXCLUDE REGEX "/platform/|/tests/")
list(REMOVE_ITEM TREK_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/lib/fvf.c ${CMAKE_CURRENT_SOURCE_DIR}/lib/fvfframe.c)      # the MS-DOS movie library; platform/shared/movie.cpp
foreach(file fvfaudio.cpp fvfaudio_opt.cpp screenio.cpp util.cpp)
  list(APPEND TREK_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/platform/dos/${file})
endforeach()

# The platform: platform/shared is for all, its directory modern for all compilers but Watcom, and one_thread for platforms without threads.
file(GLOB TREK_PLATFORM_SOURCES CONFIGURE_DEPENDS platform/shared/*.c platform/shared/*.cpp platform/shared/modern/*.c platform/shared/modern/*.cpp
  platform/shared/script/*.cpp)
if(TREK_SCUMMVM)
  include(platform/scummvm/sources.cmake)
else()
  file(GLOB TREK_OWN_SOURCES CONFIGURE_DEPENDS platform/sdl/*.cpp)
  if(EMSCRIPTEN)
    list(FILTER TREK_OWN_SOURCES EXCLUDE REGEX "/(desktop|crash)\\.cpp$")
    list(APPEND TREK_OWN_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/platform/web/web.cpp)
  endif()
endif()
list(APPEND TREK_PLATFORM_SOURCES ${TREK_OWN_SOURCES})

# A browser: threads, the browser's private file system (platform/web/web.cpp) and calls through pointers of another type, which WebAssembly
# refuses unless they are translated.  tools/build_trek_wasm.py
if(EMSCRIPTEN)
  add_compile_options(-pthread)
endif()

# Watcom 10.0a's memory layout (platform/shared/modern/compat.h).  Its language is older than C++98's: -fpermissive.
set(TREK_LAYOUT -funsigned-char -fpack-struct=1 -fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks
    -include ${CMAKE_CURRENT_SOURCE_DIR}/platform/shared/modern/compat.h)

# The same results of float arithmetic everywhere: no multiply-and-add in one step, and SSE instead of the x87's 80 bits.
list(APPEND TREK_LAYOUT -ffp-contract=off)
if(NOT EMSCRIPTEN AND CMAKE_SIZEOF_VOID_P EQUAL 4 AND CMAKE_SYSTEM_PROCESSOR MATCHES "86|AMD64")
  list(APPEND TREK_LAYOUT -msse2 -mfpmath=sse)
endif()

# The original reads a few locals before it sets them: start them all at 0, so that every system does the same.
include(CheckCXXCompilerFlag)
check_cxx_compiler_flag(-ftrivial-auto-var-init=zero TREK_HAS_AUTO_INIT)
if(TREK_HAS_AUTO_INIT)
  list(APPEND TREK_LAYOUT -ftrivial-auto-var-init=zero)
endif()

if(TREK_SCUMMVM)
  set(TREK_PLATFORM PLATFORM_SCUMMVM)
else()
  set(TREK_PLATFORM PLATFORM_SDL)
endif()
add_library(trek_game OBJECT ${TREK_SOURCES})
target_compile_definitions(trek_game PRIVATE ${TREK_PLATFORM})
target_include_directories(trek_game PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} include)
target_compile_options(trek_game PRIVATE ${TREK_LAYOUT} -fshort-enums -w
  $<$<COMPILE_LANGUAGE:C>:-std=gnu89> $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++98>
  $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_ID:GNU>>:-fpermissive>
  $<$<AND:$<COMPILE_LANGUAGE:C>,$<C_COMPILER_ID:Clang,AppleClang>>:-Wno-incompatible-pointer-types;-Wno-int-conversion>)

# The platform's files use the C++ library (TREK_NEEDS_STL), the system's headers and the C runtime under its own names (TREK_PLATFORM_FILE).
# But what plays and records scripts reads the game's structures, and is compiled as the game is.
set(TREK_PLAYER ${CMAKE_CURRENT_SOURCE_DIR}/platform/shared/script/player.cpp ${CMAKE_CURRENT_SOURCE_DIR}/platform/shared/script/view.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/platform/shared/script/recorder.cpp)
file(GLOB TREK_TEST_SOURCES CONFIGURE_DEPENDS tests/*.cpp)
list(FILTER TREK_TEST_SOURCES EXCLUDE REGEX "/dos_")                                      # Watcom builds these
set(TREK_PLATFORM_FILES ${TREK_PLATFORM_SOURCES} ${TREK_TEST_SOURCES})
list(REMOVE_ITEM TREK_PLATFORM_FILES ${TREK_PLAYER})
set_source_files_properties(${TREK_PLATFORM_FILES} PROPERTIES COMPILE_DEFINITIONS TREK_PLATFORM_FILE)
set(TREK_VERSION "dev" CACHE STRING "The version that the program shows (tools/version.py)")
set_source_files_properties(platform/shared/version.cpp PROPERTIES COMPILE_DEFINITIONS "TREK_PLATFORM_FILE;TREK_VERSION=\"${TREK_VERSION}\"")
set_source_files_properties(${TREK_PLAYER} PROPERTIES COMPILE_OPTIONS "-fshort-enums;-w;$<$<CXX_COMPILER_ID:GNU>:-fpermissive>;-UTREK_SYSTEM_HEADERS")

# ScummVM's engine is a platform of its own, outside this program: only the game's library is built here.
if(TREK_SCUMMVM)
  include(platform/scummvm/library.cmake)
  return()
endif()

if(EMSCRIPTEN)
  set(TREK_SYSTEM_HEADERS TREK_SYSTEM_HEADERS="platform/web/system_headers.h")
else()
  set(TREK_SYSTEM_HEADERS TREK_SYSTEM_HEADERS="platform/sdl/system_headers.h")
endif()
add_executable(trek ${TREK_PLATFORM_SOURCES} $<TARGET_OBJECTS:trek_game>)
if(EMSCRIPTEN)
  target_link_options(trek PRIVATE -pthread -sWASMFS -sFORCE_FILESYSTEM=1 -sPTHREAD_POOL_SIZE=8 -sEMULATE_FUNCTION_POINTER_CASTS=1 -sALLOW_MEMORY_GROWTH=1
    -sINITIAL_MEMORY=256MB -sMAXIMUM_MEMORY=2GB -sSTACK_SIZE=1MB -sENVIRONMENT=web,worker -sEXIT_RUNTIME=0)
endif()
target_compile_definitions(trek PRIVATE PLATFORM_SDL TREK_NEEDS_STL ${TREK_SYSTEM_HEADERS})
target_include_directories(trek PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} include)
target_compile_options(trek PRIVATE ${TREK_LAYOUT} $<$<COMPILE_LANGUAGE:C>:-std=gnu99> $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17>)
target_link_libraries(trek PRIVATE SDL3::SDL3)
set(TREK_ICONS ${CMAKE_CURRENT_SOURCE_DIR}/../assets/icon)        # tools/make_icons.py; macOS: tools/package.py
if(WIN32 AND EXISTS ${TREK_ICONS}/trek.ico)
  enable_language(RC)
  add_library(trek_icon OBJECT platform/sdl/trek.rc)             # apart from trek, whose options are not for the resource compiler
  target_include_directories(trek_icon PRIVATE ${TREK_ICONS})
  set_source_files_properties(platform/sdl/trek.rc PROPERTIES OBJECT_DEPENDS ${TREK_ICONS}/trek.ico)
  target_sources(trek PRIVATE $<TARGET_OBJECTS:trek_icon>)
endif()
if(NOT WIN32)
  set_target_properties(trek PROPERTIES ENABLE_EXPORTS ON)      # function names in crash reports (platform/sdl/crash.cpp)
endif()

# The tests of the readers and the saved games: tools/test_trek.py builds and runs them for every kind of computer.
set(TREK_TEST_PLATFORM ${TREK_PLATFORM_SOURCES})
list(FILTER TREK_TEST_PLATFORM EXCLUDE REGEX "/(main|desktop|video|audio|timer|screen|mixer)\\.cpp$")       # tests/test_platform.cpp has its own
add_executable(trek_tests EXCLUDE_FROM_ALL ${TREK_TEST_SOURCES} ${TREK_TEST_PLATFORM} $<TARGET_OBJECTS:trek_game>)
target_compile_definitions(trek_tests PRIVATE PLATFORM_SDL TREK_NEEDS_STL ${TREK_SYSTEM_HEADERS})
target_include_directories(trek_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} include)
target_compile_options(trek_tests PRIVATE ${TREK_LAYOUT} $<$<COMPILE_LANGUAGE:C>:-std=gnu99> $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17>)
target_link_libraries(trek_tests PRIVATE SDL3::SDL3)
if(WIN32)
  target_link_options(trek_tests PRIVATE -static-libgcc -static-libstdc++ -static)
endif()
if(WIN32)
  target_link_options(trek PRIVATE -static-libgcc -static-libstdc++ -static)
endif()
if(TREK_SANITIZE)
  foreach(target trek trek_game)
    target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-sanitize=alignment,vptr -fno-omit-frame-pointer)
  endforeach()
  target_link_options(trek PRIVATE -fsanitize=address,undefined)
endif()
if(WIN32 AND TARGET SDL3::SDL3-shared)
  add_custom_command(TARGET trek POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3-shared> $<TARGET_FILE_DIR:trek>)
endif()
