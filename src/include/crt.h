/** @file crt.h
 *  @brief Prototypes of the C runtime under the names that the original's calls have (`crt_` marks a call that is not inlined) */
#ifndef TREK_CRT_H
#define TREK_CRT_H
#include <stdio.h>
#include "types.h"

extern "C" {
int crt_abs(int value);
int crt_access(const char *path, const char *mode);
double crt_atof(const char *text);
int crt_atoi(const char *text);
int crt_close(int handle);
void crt_exit(int code);
int crt_fclose(FILE *file);
unsigned crt_fgetc(FILE *f);
char *crt_fgets(char *line, int size, FILE *file);
FILE *crt_fopen(const char *path, const char *mode);
int crt_fprintf(FILE *file, const char *format, ...);
int crt_fread(void *data, int size, int count, FILE *file);
int crt_fseek(FILE *file, int offset, int origin);
int crt_fwrite(const void *data, int size, int count, FILE *file);
char *crt_getenv(const char *name);
int crt_inp(int port);
char *crt_itoa(int value, char *text, int radix);
void *crt_malloc(size_t bytes);
int crt_memcmp(const void *a, const void *b, int bytes);
int crt_open(const char *path, int flags, ...);
int crt_outp(int port, int value);
void crt_plib_free(void *ptr);
int crt_rand(void);
void crt_sleep(int seconds);
int crt_sprintf(char *text, const char *format, ...);
void crt_srand(uint seed);
int crt_sscanf(const char *text, const char *format, ...);
int crt_stat(const char *path, void *info);
char *crt_strchr(const char *text, int c);
int crt_strcmp(const char *a, const char *b);
int crt_stricmp(const char *a, const char *b);
int crt_strncmp(const char *a, const char *b, unsigned n);
char *crt_strncpy(char *to, const char *from, int count);
int crt_strnicmp(const char *a, const char *b, int count);
char *crt_strstr(const char *text, const char *part);
int crt_strtol(const char *s, char **end, int radix);
int crt_vsprintf(char *text, const char *format, void *args);
int crt_wcpp_2_mod_register(void *module);
}

#endif
