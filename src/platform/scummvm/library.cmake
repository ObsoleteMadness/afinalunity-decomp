# The game as a library, which tools/build_scummvm.py links into ScummVM with the engine of engine/.  Read by src/CMakeLists.txt.
add_library(trek_scummvm STATIC ${TREK_PLATFORM_SOURCES} $<TARGET_OBJECTS:trek_game>)
target_compile_definitions(trek_scummvm PRIVATE PLATFORM_SCUMMVM TREK_NEEDS_STL)
target_include_directories(trek_scummvm PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} include)
target_compile_options(trek_scummvm PRIVATE ${TREK_LAYOUT} $<$<COMPILE_LANGUAGE:C>:-std=gnu99> $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17>)
