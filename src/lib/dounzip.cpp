/** @file dounzip.cpp
 *  @brief lib\dounzip.cpp: the game's resource archive (STTNG.ZIP and its .DIR index, plus loose files on CD and disk),
 *         built on pieces of Info-ZIP UnZip (public domain up to 5.40): readbuf(), readbyte(), flush(), do_string(),
 *         find_end_central_dir(), get_cdir_file_hdr() and the method switch of extract_or_test_member().
 *  @compile optimised
 *
 *  Identification [asm]+[data]:
 *  - The signatures at 0x102ca4/0x102cac/0x102cb4 are `{0,'K',1,2}`, `{0,'K',3,4}`, `{0,'K',5,6}`, and zip_open() stores 'P' into byte 0
 *    of each at run time (UnZip keeps "PK" out of its own binary so it does not look like an archive) [asm 0x14cc8].
 *  - get_cdir_file_hdr() reads CREC_SIZE (42) bytes and returns PK_EOF (51) on a short read; find_end_central_dir() reads
 *    ECREC_SIZE+4 (22) bytes; do_string() splits a name longer than FILNAMSIZ-1 (143) and seeks with UnZip's LSEEK macro (INBUFSIZ 0x800).
 *  - Error codes are UnZip's: PK_WARN 1, PK_ERR 2, PK_BADERR 3, PK_MEM 4, PK_MEM2 5, PK_NOZIP 9, PK_EOF 51, IZ_DIR 76.
 *
 *  The game's own part is the archive directory (ZipDir): instead of walking the archive's central directory, zip_open() reads
 *  `<archive>.dir` (an ecdir_rec followed by the central directory records) into a table of ZipEntry with a 4096-bucket hash on the
 *  upper-cased name.  Loose files (zip_add_file()) go into the same table with a negative offset that names their directory
 *  (zip_entry_path()).  Files are read whole into memory (zip_load()) or opened into one of 30 ZipOpen slots (zip_fopen()).
 *  Built optimised (no `mov ebp,esp` frame in the original): verify_trek.py compiles this file with OPT_FLAGS. */

#include "minmax.h"
#include "codes.h"
#include "platform.h"
#include "types.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <io.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>

/* the original calls each of these functions; no inline expansion of this file's functions (-oe would) */
#pragma inline_depth(0)

typedef unsigned char  uch;
typedef unsigned short ush;
typedef unsigned long  ulg;

#define DOUNZIP_FILE "..\\lib\\dounzip.cpp"

#define MAX_READ_BYTES 0x5000   /**< size of the input buffer, the most read at once */
#define INBUFSIZ     0x800      /**< UnZip's input buffer size, as LSEEK uses it [asm 0x15e8c] */
#define WSIZE        0x8000
#define FILNAMSIZ    0x90       /**< [asm 0x15e29] */
#define CREC_SIZE    42
#define ECREC_SIZE   18

#define PK_COOL      0
#define PK_WARN      1
#define PK_ERR       2
#define PK_BADERR    3
#define PK_MEM       4
#define PK_MEM2      5
#define PK_NOZIP     9
#define PK_EOF       51
#define IZ_DIR       76

#define SKIP         0          /**< do_string() options */
#define DISPLAY      1
#define FILENAME     2

#define STORED       0
#define SHRUNK       1
#define REDUCED1     2
#define REDUCED2     3
#define REDUCED3     4
#define REDUCED4     5
#define IMPLODED     6
#define DEFLATED     8

#pragma pack(4)
/** UnZip's central directory file header, unpacked (unzip.h cdir_file_hdr), 44 bytes. */
struct cdir_file_hdr {
    uch version_made_by[2];
    uch version_needed_to_extract[2];
    ush general_purpose_bit_flag;
    ush compression_method;             /**< +0x06 */
    ush last_mod_file_time;
    ush last_mod_file_date;
    ulg crc32;
    ulg csize;                          /**< +0x10 */
    ulg ucsize;                         /**< +0x14 */
    ush filename_length;                /**< +0x18 */
    ush extra_field_length;
    ush file_comment_length;            /**< +0x1c */
    ush disk_number_start;
    ush internal_file_attributes;
    ulg external_file_attributes;       /**< +0x24 */
    ulg relative_offset_local_header;   /**< +0x28 */
};

/** UnZip's end-of-central-directory record, unpacked (unzip.h ecdir_rec), 20 bytes: also the head of the game's `.dir` files. */
struct ecdir_rec {
    ush number_this_disk;
    ush num_disk_with_start_central_dir;
    ush num_entries_centrl_dir_ths_disk;
    ush total_entries_central_dir;      /**< +0x06 */
    ulg size_central_directory;
    ulg offset_start_central_directory;
    ush zipfile_comment_length;
};

/** One file the game can open, 32 bytes [asm 0x1602c: `shl eax,5`]. */
struct ZipEntry {
    char      name[14];     /**< +0x00 8.3 name, at most 13 characters */
    short     method;       /**< +0x0e compression method (STORED / DEFLATED); 0 for a loose file */
    long      offset;       /**< +0x10 offset of the data in the archive; < 0: a loose file, -offset its directory (zip_entry_path()) */
    ulg       ucsize;       /**< +0x14 size of the file */
    long      csize;        /**< +0x18 size of its data in the archive (signed: zip_load() compares it with `jle` [asm 0x155c5]) */
    ZipEntry *next;         /**< +0x1c next entry in the same hash bucket */
};

/** A file opened with zip_fopen(), 24 bytes. */
struct ZipOpen {
    int   fd;               /**< +0x00 file handle, or -1 when the file was decompressed into data */
    long  base;             /**< +0x04 offset of the file in fd (0 for a loose file) */
    long  pos;              /**< +0x08 read position */
    ulg   size;             /**< +0x0c file size; 0 marks a free slot */
    uch  *data;             /**< +0x10 the decompressed file (fd == -1) */
    char *name;             /**< +0x14 copy of the name */
};

/** The archive directory (one instance, DOS 0x18aafc). */
struct ZipDir {
    ZipEntry *hash[0x1000]; /**< +0x0000 bucket heads (zip_hash()) */
    ZipEntry *entries;      /**< +0x4000 */
    int       count;        /**< +0x4004 */
    int       capacity;     /**< +0x4008 */
    char      path[0x90];   /**< +0x400c install directory, for the loose files of codes 0x40.. (zip_set_path()) */
    ZipOpen   open[30];     /**< +0x409c */
};

/** A file name with the code of its directory in the last byte, as zip_add_file() takes it (newwins 0x20e1b). */
struct ZipName {
    char        name[13];
    signed char where;      /**< 0x20.. CD directories, 0x40.. install directories (zip_entry_path()) */
};
#pragma pack()

/* ---- UnZip's globals [data] ---- */
char  central_hdr_sig[5] = { 0, 'K', 1, 2 };   /**< DOS 0x102ca4 */
char  local_hdr_sig[5]   = { 0, 'K', 3, 4 };   /**< DOS 0x102cac */
char  end_central_sig[5] = { 0, 'K', 5, 6 };   /**< DOS 0x102cb4 */

char  unzip_busy;           /**< DOS 0x1896c8: set while zip_extract() reads the archive */
uch  *slide;                /**< DOS 0x1896cc: the 32K inflate window */
uch  *inptr;                /**< DOS 0x1896d0 */
int   incnt;                /**< DOS 0x1896d4 */
int   inbufsiz;             /**< DOS 0x1896d8: bytes readbuf() reads at a time (INBUFSIZ, or the entry's size up to MAX_READ_BYTES) */
long  csize;                /**< DOS 0x1896dc */
extern int zipfd;          /**< DOS 0x1896e0 */
extern char zipfn[0x40];   /**< DOS 0x1896e4 */
uch  *outbuf;               /**< DOS 0x189724: zip_load()'s output */
ulg   outcnt;               /**< DOS 0x189728 */
long  cur_zipfile_bufstart; /**< DOS 0x18972c */
long  ziplen;               /**< DOS 0x189730 */
uch  *inbuf;                /**< DOS 0x189734 */
uch  *hold;                 /**< DOS 0x189738 */

extern char g_cd_path[];    /**< DOS 0x1895f0: the CD's data directory */

/* ---- the rest of the game ---- */
ush   cpputils_read_u16(uch *b);                                     /**< DOS 0x14bb0 (cpputils) */
ulg   cpputils_read_u32(uch *sig);                                   /**< DOS 0x14bc4 (cpputils) */
void *mem_alloc(unsigned size, const char *tag, const char *file, int line);   /**< DOS 0x276ec */
bool mem_free(void *ptr, char *file, int line);                          /**< DOS 0x27714 */
void *util_alloc_zeroed_array(unsigned size, const char *file, int line);            /**< DOS 0x279e0 */
void util_free(void *ptr);                                                       /**< DOS 0x279d0 */
char *util_strdup(const char *s);                                                /**< DOS 0x27a08: copy of a string */
void  sounds_service(void);                                                       /**< DOS 0x234a4: keeps the sound going */
int   inflate(void);                                                            /**< DOS 0x198f4 (inflate.cpp) */
int   inflate_free(void);                                                       /**< DOS 0x1995c (inflate.cpp) */

void zip_add_entry(ZipDir *z, char *name, int method, ulg ucsize, long csize, long offset, unsigned namelen);
int  process_cdir_file_hdr(cdir_file_hdr *crec);
int  get_cdir_file_hdr(cdir_file_hdr *crec);
int  do_string(unsigned len, unsigned option, char *buf);
int  readbuf(char *buf, unsigned size);
int  zip_hash(char *name);
ZipEntry *zip_find(ZipDir *z, char *name);
int  zip_extract(unsigned method, long ucsize);

/** @brief Opens the archive and reads its directory from `<zipname>.dir`; with no archive, only makes the empty table.
 *  @param progress called with the number of entries still to read.
 *  @return 0, or UnZip's error: PK_MEM, PK_NOZIP, IZ_DIR.
 *  @note [asm] DOS 0x14c48.  UnZip's do_seekable()/process_cdir() shape; the central directory comes from the .dir file.
 *  @note NEAR (0.98): the empty-table branch stores the constant 30 where the original computes `xor eax,eax; add eax,0x1e`
 *        (n + 30 with n known to be 0, not folded); no source form tried reproduces it. */
int zip_open(ZipDir *z, char *zipname, void (*progress)(int))
{
    char filename[FILNAMSIZ];
    char dirname[FILNAMSIZ];
    struct stat statbuf;
    cdir_file_hdr crec;
    ecdir_rec ecrec;
    char sig[5];
    char *p;
    int error = 0, error_in_archive = 0;
    int savefd;
    ush n = 0;

    memset(z, 0, sizeof(z->hash));
    if (zipname == NULL) {
        z->count = 0;
        z->capacity = n + 30;
        z->entries = (ZipEntry *)util_alloc_zeroed_array(z->capacity * sizeof(ZipEntry), DOUNZIP_FILE, 164);
        return 0;
    }
    local_hdr_sig[0] = end_central_sig[0] = central_hdr_sig[0] = 'P';
    slide = (uch *)mem_alloc(WSIZE, "slide", DOUNZIP_FILE, 175);
    if (slide == NULL)
        return PK_MEM;
    if (stat(zipname, &statbuf) || (error = (ush)(statbuf.st_mode & S_IFMT) == (ush)S_IFDIR) != 0) {
        free(slide);
        return error ? IZ_DIR : PK_NOZIP;
    }
    ziplen = statbuf.st_size;
    strcpy(zipfn, zipname);
    if ((zipfd = open(zipname, O_RDONLY | O_BINARY)) < 0) {
        free(slide);
        return PK_MEM;
    }
    cur_zipfile_bufstart = 0;
    inbufsiz = INBUFSIZ;
    inbuf = (uch *)mem_alloc(MAX_READ_BYTES, "inbuf", DOUNZIP_FILE, 196);
    if (inbuf == NULL)
        return PK_MEM;
    hold = inbuf + inbufsiz;
    inptr = inbuf;

    strcpy(dirname, zipname);
    if ((p = strrchr(dirname, '.')) != NULL)
        strcpy(p, ".dir");
    else
        strcat(dirname, ".dir");
    savefd = zipfd;
    if ((zipfd = open(dirname, O_RDONLY | O_BINARY)) < 0) {
        free(slide);
        free(inbuf);
        close(savefd);
        return PK_MEM;
    }
    if (read(zipfd, &ecrec, sizeof(ecrec)) < 0) {
        free(slide);
        free(inbuf);
        close(savefd);
        return PK_MEM;
    }
    z->count = 0;
    n = ecrec.total_entries_central_dir;
    z->capacity = n + 30;
    z->entries = (ZipEntry *)util_alloc_zeroed_array(z->capacity * sizeof(ZipEntry), DOUNZIP_FILE, 304);
    while (n--) {
        (*progress)(n);
        if (readbuf(sig, 4) <= 0)
            break;
        if (strncmp(sig, central_hdr_sig, 4))
            break;
        if (process_cdir_file_hdr(&crec) != 0)
            break;
        if ((error = do_string(crec.filename_length, FILENAME, filename)) != 0) {
            if (error > error_in_archive)
                error_in_archive = error;
            if (error > PK_WARN)
                break;
        }
        if ((error = do_string(crec.file_comment_length, SKIP, NULL)) != 0) {
            if (error > error_in_archive)
                error_in_archive = error;
            if (error > PK_WARN)
                break;
        }
        zip_add_entry(z, filename, crec.compression_method, crec.ucsize, crec.csize,
                      crec.relative_offset_local_header + 30 + crec.filename_length, crec.filename_length);
    }
    close(zipfd);
    zipfd = savefd;
    return 0;
}

/** @brief Closes the archive and frees the buffers and the table.
 *  @note [asm] DOS 0x150d8. */
int zip_close(ZipDir *z)
{
    free(slide);
    free(inbuf);
    util_free(z->entries);
    close(zipfd);
    return 0;
}

/** @brief Builds the path of a loose file from its directory code.
 *  @param base the install directory (ZipDir::path); codes 0x20.. use the CD's (g_cd_path).
 *  @note [asm] DOS 0x1520c. */
void zip_entry_path(char *base, char *out, char *name, long offset)
{
    switch (-offset) {
    case CD_ROOT: sprintf(out, "%s%s", g_cd_path, name); return;
    case CD_MISC: sprintf(out, "%sMISC\\%s", g_cd_path, name); return;
    case CD_VOICE: sprintf(out, "%sVOICE\\%s", g_cd_path, name); return;
    case CD_SCR: sprintf(out, "%sSCR\\%s", g_cd_path, name); return;
    case CD_BST: sprintf(out, "%sBST\\%s", g_cd_path, name); return;
    case CD_VOICE_0: sprintf(out, "%sVOICE.0\\%s", g_cd_path, name); return;
    case CD_VOICE_1: sprintf(out, "%sVOICE.1\\%s", g_cd_path, name); return;
    case CD_VOICE_2: sprintf(out, "%sVOICE.2\\%s", g_cd_path, name); return;
    case CD_VOICE_3: sprintf(out, "%sVOICE.3\\%s", g_cd_path, name); return;
    case CD_VOICE_4: sprintf(out, "%sVOICE.4\\%s", g_cd_path, name); return;
    case CD_VOICE_5: sprintf(out, "%sVOICE.5\\%s", g_cd_path, name); return;
    case CD_VOICE_6: sprintf(out, "%sVOICE.6\\%s", g_cd_path, name); return;
    case CD_VOICE_7: sprintf(out, "%sVOICE.7\\%s", g_cd_path, name); return;
    case CD_VOICE_8: sprintf(out, "%sVOICE.8\\%s", g_cd_path, name); return;
    case CD_VOICE_F: sprintf(out, "%sVOICE.f\\%s", g_cd_path, name); return;
    case CD_VOICE_9: sprintf(out, "%sVOICE.9\\%s", g_cd_path, name); return;
    case BASE_ROOT: sprintf(out, "%s%s", base, name); return;
    case BASE_MISC: sprintf(out, "%sMISC\\%s", base, name); return;
    case BASE_VOICE: sprintf(out, "%sVOICE\\%s", base, name); return;
    case BASE_SCR: sprintf(out, "%sSCR\\%s", base, name); return;
    case BASE_BST: sprintf(out, "%sBST\\%s", base, name); return;
    case BASE_VOICE_0: sprintf(out, "%sVOICE.0\\%s", base, name); return;
    case BASE_VOICE_1: sprintf(out, "%sVOICE.1\\%s", base, name); return;
    case BASE_VOICE_2: sprintf(out, "%sVOICE.2\\%s", base, name); return;
    case BASE_VOICE_3: sprintf(out, "%sVOICE.3\\%s", base, name); return;
    case BASE_VOICE_4: sprintf(out, "%sVOICE.4\\%s", base, name); return;
    case BASE_VOICE_5: sprintf(out, "%sVOICE.5\\%s", base, name); return;
    case BASE_VOICE_6: sprintf(out, "%sVOICE.6\\%s", base, name); return;
    case BASE_VOICE_7: sprintf(out, "%sVOICE.7\\%s", base, name); return;
    case BASE_VOICE_8: sprintf(out, "%sVOICE.8\\%s", base, name); return;
    case BASE_VOICE_F: sprintf(out, "%sVOICE.f\\%s", base, name); return;
    case BASE_VOICE_9: sprintf(out, "%sVOICE.9\\%s", base, name); return;
    }
}

/** @brief Reads a whole file into a new block (the file's data followed by its name).
 *  @param data receives the block; @param size receives the file size (may be NULL).
 *  @return 0, or -1.
 *  @note [asm] DOS 0x154bc. */
int zip_load(ZipDir *z, char *name, uch **data, ulg *size)
{
    char path[FILNAMSIZ];
    ZipEntry *e;
    int fd;

    if ((e = zip_find(z, name)) == NULL)
        return -1;
    if (e->offset < 0) {
        zip_entry_path(z->path, path, name, e->offset);
        if ((fd = open(path, O_RDONLY | O_BINARY)) < 0 ||
            (outbuf = (uch *)mem_alloc(e->ucsize + strlen(name) + 1, name, DOUNZIP_FILE, 564)) == NULL)
            return -1;
        read(fd, outbuf, e->ucsize);
        strcpy((char *)outbuf + e->ucsize, name);
        close(fd);
    } else {
        if (e->csize > MAX_READ_BYTES)
            inbufsiz = MAX_READ_BYTES;
        else
            inbufsiz = e->csize;
        inptr = inbuf;
        incnt = 0;
        if ((outbuf = (uch *)mem_alloc(e->ucsize + strlen(name) + 1, name, DOUNZIP_FILE, 590)) == NULL)
            return -1;
        outcnt = 0;
        sounds_service();
        lseek(zipfd, e->offset, SEEK_SET);
        if (zip_extract(e->method, e->csize) != 0) {
            free(outbuf);
            return -1;
        }
        strcpy((char *)outbuf + e->ucsize, name);
        sounds_service();
    }
    *data = outbuf;
    if (size != NULL)
        *size = e->ucsize;
    return 0;
}

/** @brief UnZip's process_cdir_file_hdr() with everything after get_cdir_file_hdr() taken out.
 *  @note [asm] DOS 0x156d4. */
int process_cdir_file_hdr(cdir_file_hdr *crec)
{
    int error;

    if ((error = get_cdir_file_hdr(crec)) != 0)
        return error;
    return error;
}

/** @brief The method switch of UnZip's extract_or_test_member(): stored data is read straight into outbuf, deflated data inflated.
 *  @return 0, PK_WARN for an unknown method, PK_MEM2 / PK_ERR when inflate() fails.
 *  @note [asm] DOS 0x15708.  Cases 1-6 (shrink, reduce, implode) are empty: the game's archive has only methods 0 and 8. */
int zip_extract(unsigned method, long ucsize)
{
    int r, error = PK_COOL;
    uch *p;
    long n;

    switch (method) {
    case STORED:
        unzip_busy = 1;
        p = outbuf;
        do {
            if (ucsize > MAX_READ_BYTES)
                n = MAX_READ_BYTES;
            else
                n = ucsize;
            read(zipfd, p, n);
            ucsize -= n;
            p += n;
            sounds_service();
        } while (ucsize > 0);
        unzip_busy = 0;
        return error;
    case SHRUNK:
        break;
    case REDUCED1:
    case REDUCED2:
    case REDUCED3:
    case REDUCED4:
        break;
    case IMPLODED:
        break;
    case DEFLATED:
        csize = ucsize;
        unzip_busy = 1;
        if ((r = inflate()) != 0) {
            if (r == 3)
                error = PK_MEM2;
            else
                error = PK_ERR;
        }
        unzip_busy = 0;
        inflate_free();
        return error;
    default:
        error = PK_WARN;
        break;
    }
    return error;
}

/** @brief UnZip's readbuf(): copies size bytes from the archive, refilling the input buffer.
 *  @return the bytes copied, or -1 on a read error.
 *  @note [asm] DOS 0x157bc. */
int readbuf(char *buf, unsigned size)
{
    unsigned count;
    unsigned n;

    n = size;
    while (size) {
        if (incnt == 0) {
            if ((incnt = read(zipfd, inbuf, inbufsiz)) == 0)
                return n - size;
            else if (incnt < 0)
                return -1;
            cur_zipfile_bufstart += inbufsiz;
            inptr = inbuf;
        }
        count = MIN(size, incnt);
        memcpy(buf, inptr, count);
        buf += count;
        inptr += count;
        incnt -= count;
        size -= count;
    }
    return n;
}

/** @brief UnZip's readbyte(): refills the input buffer and returns its first byte (NEXTBYTE in inflate.cpp).
 *  @note [asm] DOS 0x15890. */
int readbyte(void)
{
    sounds_service();
    if ((incnt = read(zipfd, inbuf, inbufsiz)) <= 0)
        return EOF;
    sounds_service();
    cur_zipfile_bufstart += inbufsiz;
    inptr = inbuf;
    --incnt;
    return *inptr++;
}

/** @brief UnZip's flush(): here, appends size bytes of the window to outbuf.
 *  @note [asm] DOS 0x15908. */
int flush(uch *rawbuf, ulg size, int unshrink)
{
    if (size == 0)
        return 0;
    memcpy(outbuf + outcnt, rawbuf, size);
    outcnt += size;
    return 0;
}

/** @brief UnZip's find_end_central_dir(): finds the end-of-central-directory record in the last searchlen bytes and unpacks it.
 *  @return PK_COOL, PK_ERR when it is not found, PK_EOF.
 *  @note [asm] DOS 0x15954 (Ghidra listed 0x15951, 3 bytes of alignment filler before it).  Not called: zip_open() reads the .dir file instead. */
int find_end_central_dir(long searchlen, ecdir_rec *ecrec)
{
    int i, numblks, found = 0;
    long tail_len;
    uch byterec[ECREC_SIZE + 4];

    if (ziplen <= inbufsiz) {
        lseek(zipfd, 0L, SEEK_SET);
        if ((incnt = read(zipfd, inbuf, ziplen)) == ziplen)
            for (inptr = inbuf + ziplen - 22; inptr >= inbuf; --inptr)
                if (*inptr == 'P' && !strncmp((char *)inptr, end_central_sig, 4)) {
                    incnt -= inptr - inbuf;
                    found = 1;
                    break;
                }
    } else {
        tail_len = ziplen % inbufsiz;
        if (tail_len > ECREC_SIZE) {
            cur_zipfile_bufstart = lseek(zipfd, ziplen - tail_len, SEEK_SET);
            if ((incnt = read(zipfd, inbuf, tail_len)) != tail_len)
                goto fail;
            for (inptr = inbuf + tail_len - 22; inptr >= inbuf; --inptr)
                if (*inptr == 'P' && !strncmp((char *)inptr, end_central_sig, 4)) {
                    incnt -= inptr - inbuf;
                    found = 1;
                    break;
                }
            strncpy((char *)hold, (char *)inbuf, 3);
        } else {
            cur_zipfile_bufstart = ziplen - tail_len;
        }
        numblks = (searchlen - tail_len + (inbufsiz - 1)) / inbufsiz;
        for (i = 1; !found && i <= numblks; ++i) {
            cur_zipfile_bufstart -= inbufsiz;
            lseek(zipfd, cur_zipfile_bufstart, SEEK_SET);
            if ((incnt = read(zipfd, inbuf, inbufsiz)) != inbufsiz)
                break;
            for (inptr = inbuf + inbufsiz - 1; inptr >= inbuf; --inptr)
                if (*inptr == 'P' && !strncmp((char *)inptr, end_central_sig, 4)) {
                    incnt -= inptr - inbuf;
                    found = 1;
                    break;
                }
            strncpy((char *)hold, (char *)inbuf, 3);
        }
    }
fail:
    if (!found)
        return PK_ERR;
    if (readbuf((char *)byterec, ECREC_SIZE + 4) <= 0)
        return PK_EOF;
    ecrec->number_this_disk = cpputils_read_u16(&byterec[4]);
    ecrec->num_disk_with_start_central_dir = cpputils_read_u16(&byterec[6]);
    ecrec->num_entries_centrl_dir_ths_disk = cpputils_read_u16(&byterec[8]);
    ecrec->total_entries_central_dir = cpputils_read_u16(&byterec[10]);
    ecrec->size_central_directory = cpputils_read_u32(&byterec[12]);
    ecrec->offset_start_central_directory = cpputils_read_u32(&byterec[16]);
    ecrec->zipfile_comment_length = cpputils_read_u16(&byterec[20]);
    return PK_COOL;
}

/** @brief UnZip's get_cdir_file_hdr(): reads and unpacks one central directory record (after its signature).
 *  @note [asm] DOS 0x15cdc. */
int get_cdir_file_hdr(cdir_file_hdr *crec)
{
    uch byterec[CREC_SIZE];

    if (readbuf((char *)byterec, CREC_SIZE) <= 0)
        return PK_EOF;
    crec->version_made_by[0] = byterec[0];
    crec->version_made_by[1] = byterec[1];
    crec->version_needed_to_extract[0] = byterec[2];
    crec->version_needed_to_extract[1] = byterec[3];
    crec->general_purpose_bit_flag = cpputils_read_u16(&byterec[4]);
    crec->compression_method = cpputils_read_u16(&byterec[6]);
    crec->last_mod_file_time = cpputils_read_u16(&byterec[8]);
    crec->last_mod_file_date = cpputils_read_u16(&byterec[10]);
    crec->crc32 = cpputils_read_u32(&byterec[12]);
    crec->csize = cpputils_read_u32(&byterec[16]);
    crec->ucsize = cpputils_read_u32(&byterec[20]);
    crec->filename_length = cpputils_read_u16(&byterec[24]);
    crec->extra_field_length = cpputils_read_u16(&byterec[26]);
    crec->file_comment_length = cpputils_read_u16(&byterec[28]);
    crec->disk_number_start = cpputils_read_u16(&byterec[30]);
    crec->internal_file_attributes = cpputils_read_u16(&byterec[32]);
    crec->external_file_attributes = cpputils_read_u32(&byterec[34]);
    crec->relative_offset_local_header = cpputils_read_u32(&byterec[38]);
    return PK_COOL;
}

/** @brief UnZip's do_string(): reads a name into buf (FILENAME) or skips len bytes of the archive (SKIP).
 *  @return PK_COOL, PK_WARN (name truncated), PK_BADERR, PK_EOF.
 *  @note [asm] DOS 0x15e0c.  The seek is UnZip's LSEEK macro, written out with its block-local variables (the register
 *        allocation only matches with them local to the block). */
int do_string(unsigned len, unsigned option, char *buf)
{
    int error = PK_COOL;
    ush extra_len;

    if (!len)
        return PK_COOL;
    switch (option) {
    case DISPLAY:
    case FILENAME:
        extra_len = 0;
        if (len >= FILNAMSIZ) {
            error = PK_WARN;
            extra_len = len - FILNAMSIZ + 1;
            len = FILNAMSIZ - 1;
        }
        if (readbuf(buf, len) <= 0)
            return PK_EOF;
        buf[len] = '\0';
        if (!extra_len)
            break;
        len = extra_len;
        /* fall through */
    case SKIP:
        {
            long request = cur_zipfile_bufstart + (inptr - inbuf) + len, inbuf_offset = request % INBUFSIZ,
                 bufstart = request - inbuf_offset;
            if (request < 0)
                return PK_BADERR;
            if (bufstart != cur_zipfile_bufstart) {
                cur_zipfile_bufstart = lseek(zipfd, bufstart, SEEK_SET);
                if ((incnt = read(zipfd, inbuf, INBUFSIZ)) <= 0)
                    return PK_EOF;
                inptr = inbuf + inbuf_offset;
                incnt -= inbuf_offset;
            } else {
                incnt += (inptr - inbuf) - inbuf_offset;
                inptr = inbuf + inbuf_offset;
            }
        }
        break;
    }
    return error;
}

/** @brief Hash of a file name: the sum of its upper-cased characters times their position, in 0..0xfff.
 *  @note [asm] DOS 0x15f48. */
int zip_hash(char *name)
{
    int mult = 1;
    int sum = 0;

    while (*name) {
        sum += toupper((signed char)*name) * mult;
        name++;
        mult++;
    }
    return (sum & 0xffffff) % 0x1000;
}

/** @brief Finds a file in the table (names compared without case).
 *  @note [asm] DOS 0x15f90.
 *  @note NEAR (0.65): same loop and calls; the original keeps the loop's entry pointer in edi and *pp in ebp (it saves
 *        ebx/esi/edi/ebp), 10.0a needs only ebx/esi.  Variants of the loop tried: for, while, entry-pointer and pointer-pointer forms. */
ZipEntry *zip_find(ZipDir *z, char *name)
{
    ZipEntry **pp;
    ZipEntry *e;

    pp = &z->hash[zip_hash(name)];
    if (*pp != NULL) {
        e = *pp;
        while (e != NULL) {
            if (stricmp((*pp)->name, name) == 0)
                return *pp;
            e = (*pp)->next;
            pp = &(*pp)->next;
        }
    }
    return NULL;
}

/** @brief Sets the install directory used for the loose files of codes 0x40.. .
 *  @note [asm] DOS 0x15fe0.  The test was meant to add a missing '\\'; as written it only rewrites the terminator. */
void zip_set_path(ZipDir *z, char *path)
{
    char *p;

    strcpy(z->path, path);
    p = &z->path[strlen(path) - 1];
    if (*p != '\\')
        *++p = '\0';
}

/** @brief Adds a file to the table, growing it by 20% when full.
 *  @note [asm] DOS 0x1602c.
 *  @note NEAR (0.85): the growth loops rotate differently (the original enters the next-pointer loop at its test, and rebases
 *        with `add edx,ebp` where 10.0a uses `lea esi,[edx+ebp]`); everything after the growth block matches. */
void zip_add_entry(ZipDir *z, char *name, int method, ulg ucsize, long csize, long offset, unsigned namelen)
{
  ZipEntry *n;
  ZipEntry **pp;
  int i;

  if (z->count >= z->capacity) {
    if (!z->capacity) {
      z->capacity = 1;
      n = (ZipEntry *)util_alloc_zeroed_array(sizeof(ZipEntry), DOUNZIP_FILE, 1301);
      n->next = NULL;
      z->entries = n;
    }
    else {
      n = (ZipEntry *)util_alloc_zeroed_array((z->capacity * 120 / 100) * sizeof(ZipEntry), DOUNZIP_FILE, 1306);
      memcpy(n, z->entries, z->capacity * sizeof(ZipEntry));
      for (i = 0; i < z->capacity; i++) {
        if (n[i].next != NULL) {
          n[i].next = (ZipEntry *)((char *)z->entries[i].next - (char *)z->entries + (char *)n);
        }
      }
      for (pp = z->hash; pp != &z->hash[0x1000]; pp++) {
        if (*pp != NULL) {
          *pp = (ZipEntry *)((char *)*pp - (char *)z->entries + (char *)n);
        }
      }
      z->capacity = z->capacity * 120 / 100;
      util_free(z->entries);
      z->entries = n;
    }
  }
  z->entries[z->count].method = method;
  z->entries[z->count].offset = offset;
  z->entries[z->count].ucsize = ucsize;
  z->entries[z->count].csize = csize;
  z->entries[z->count].next = NULL;
  if (namelen < 14) {
    strcpy(z->entries[z->count].name, name);
  }
  else {
    strncpy(z->entries[z->count].name, name, 13);
    z->entries[z->count].name[13] = '\0';
  }
  pp = &z->hash[zip_hash(name)];
  if (*pp != NULL) {
    do {
      pp = &(*pp)->next;
    } while (*pp != NULL);
    *pp = &z->entries[z->count];
  }
  else {
    *pp = &z->entries[z->count];
  }
  z->count++;
}

/** @brief Adds a loose file, or turns an archive entry of the same name into the loose file.
 *  @note [asm] DOS 0x162b0.
 *  @note NEAR (0.71): the same register-allocation difference as zip_find() (z kept in edx, the entry pointer in edi). */
void zip_add_file(ZipDir *z, ZipName *f, ulg size)
{
    ZipEntry **pp;
    ZipEntry *e;

    pp = &z->hash[zip_hash(f->name)];
    if (*pp != NULL) {
        e = *pp;
        while (e != NULL) {
            if (stricmp(f->name, (*pp)->name) == 0) {
                (*pp)->method = 0;
                (*pp)->offset = -f->where;
                (*pp)->ucsize = size;
                (*pp)->csize = size;
                break;
            }
            e = (*pp)->next;
            pp = &(*pp)->next;
        }
        if (*pp != NULL)
            return;
    }
    zip_add_entry(z, f->name, 0, size, size, -f->where, strlen(f->name));
}

/** @brief Opens a file into a free slot: loose files and stored entries are read in place, deflated entries decompressed whole.
 *  @param size receives the file size.
 *  @return the slot, or -1.
 *  @note [asm] DOS 0x1636c. */
int zip_fopen(ZipDir *z, char *name, ulg *size)
{
    char path[FILNAMSIZ];
    ZipEntry *e;
    int i;

    for (i = 0; i < 30; i++)
        if (z->open[i].size == 0)
            break;
    if (i == 30) {
        for (i = 0; i < 30; i++)
            ;
        return -1;
    }
    if ((e = zip_find(z, name)) == NULL)
        return -1;
    if (e->offset < 0) {
        zip_entry_path(z->path, path, name, e->offset);
        if ((z->open[i].fd = open(path, O_RDONLY | O_BINARY)) < 0)
            return -1;
        z->open[i].base = 0;
        z->open[i].size = e->ucsize;
    } else if (e->method == STORED) {
        z->open[i].fd = zipfd;
        z->open[i].base = e->offset;
        z->open[i].size = e->ucsize;
    } else {
        z->open[i].fd = -1;
        z->open[i].base = e->offset;
        z->open[i].size = e->ucsize;
        if (zip_load(z, name, &z->open[i].data, size) == -1)
            return -1;
    }
    z->open[i].name = util_strdup(name);
    z->open[i].pos = 0;
    *size = z->open[i].size;
    return i;
}

/** @brief Closes a slot.
 *  @note [asm] DOS 0x16500. */
void zip_fclose(ZipDir *z, int slot)
{
    if (z->open[slot].fd == -1)
        mem_free(z->open[slot].data, DOUNZIP_FILE, 1431);
    else if (z->open[slot].base == 0)
        close(z->open[slot].fd);
    z->open[slot].size = 0;
    if (z->open[slot].name != NULL)
        mem_free(z->open[slot].name, DOUNZIP_FILE, 1440);
}

/** @brief Moves a slot's read position (SEEK_SET / SEEK_CUR; SEEK_END moves back from the current position).
 *  @note [asm] DOS 0x16594. */
void zip_fseek(ZipDir *z, int slot, long offset, unsigned whence)
{
    switch (whence) {
    case SEEK_SET:
        z->open[slot].pos = offset;
        break;
    case SEEK_CUR:
        z->open[slot].pos += offset;
        break;
    case SEEK_END:
        z->open[slot].pos -= offset;
        break;
    }
}

/** @brief Reads n bytes from a slot; a file in the archive is read without moving the archive's position while zip_extract() runs.
 *  @return the bytes read.
 *  @note [asm] DOS 0x165e0.
 *  @note NEAR (0.97): the original reads zipfd from memory again for the lseek() after comparing it; 10.0a reuses the register. */
ulg zip_fread(ZipDir *z, int slot, void *buf, ulg n)
{
  long here;

  sounds_service();
  if (z->open[slot].fd == -1) {
    memcpy(buf, z->open[slot].data + z->open[slot].pos, n);
  }
  else if (unzip_busy && zipfd == z->open[slot].fd) {
    here = lseek(zipfd, 0, SEEK_CUR);
    lseek(zipfd, z->open[slot].base + z->open[slot].pos, SEEK_SET);
    n = read(zipfd, buf, n);
    lseek(zipfd, here, SEEK_SET);
  }
  else {
    lseek(z->open[slot].fd, z->open[slot].base + z->open[slot].pos, SEEK_SET);
    if (z->open[slot].pos + n > z->open[slot].size) {
      n = z->open[slot].size - z->open[slot].pos;
    }
    n = read(z->open[slot].fd, buf, n);
  }
  z->open[slot].pos += n;
  sounds_service();
  return n;
}
