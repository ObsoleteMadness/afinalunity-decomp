/* SDL's and Emscripten's headers, for platform/shared/modern/compat.h, which reads them before it changes the meaning of `long` and `bool`. */
#include <SDL3/SDL.h>
#include <emscripten.h>
#include <emscripten/wasmfs.h>
