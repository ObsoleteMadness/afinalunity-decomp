/** @file options.h
 *  @brief The options (sttng.ini) of a first start, for printf with two paths: of the installed game with a backslash behind it, and of the CD. */
#ifndef TREK_SHARED_OPTIONS_H
#define TREK_SHARED_OPTIONS_H

#define FIRST_OPTIONS \
    "; Star Trek: The Next Generation, IBM Version.\n" \
    "Audio=SB16\nPort=0x220\nIRQ=0x7\nDMA=0x5\nVideo=HI16\nSound=ON\nMusic=ON\nVoices=ON\nMovies=ON\nAdvice=0x0\nVolMusic=0x7fff\n" \
    "VolSound=0x7fff\nDialogs=OFF\nScale=ON\nDPixel=ON\nPath=%s\\\nCD=%s\\\nUniVESA=OFF\n"

#endif
