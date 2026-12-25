/** @file directory.h
 *  @brief For compilers other than Watcom: reading a directory with DOS's own calls (the part of Watcom's <dos.h> that newwins_register_directory uses). */
#ifndef TREK_SHARED_DIRECTORY_H
#define TREK_SHARED_DIRECTORY_H

/** One file of a directory. */
struct find_t {
  void *search;                 /**< the open search */
  unsigned size;                /**< bytes */
  char name[256];
};

/** Finds the first file that a pattern such as "C:\GAME\*.*" names; directories are left out.  0, or nonzero when there is none. */
unsigned _dos_findfirst(const char *pattern, unsigned attributes, struct find_t *found);
/** The next one: 0, or nonzero at the end. */
unsigned _dos_findnext(struct find_t *found);

#endif
