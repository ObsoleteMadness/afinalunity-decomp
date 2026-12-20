/** @file inflate.cpp
 *  @brief lib\inflate.cpp: the deflate decompressor, Mark Adler's Info-ZIP UnZip inflate.c (public domain) as the game built it.
 *  @compile optimised
 *
 *  Identification [asm]+[data]: the nine functions at 0x18050-0x19997 are inflate.c's huft_build, huft_free, inflate_codes,
 *  inflate_stored, inflate_fixed, inflate_dynamic, inflate_block, inflate and inflate_free, in that order; the tables at 0x102d6c are
 *  border[], cplens[], cplext[], cpdist[], cpdext[] and mask_bits[] back to back, then lbits/dbits; `nl = 257 + (b & 0x1f)` etc.
 *  The version is c14i or later (UnZip 5.1x, 1994): v[] and l[] are static arrays (c14c), fixed_tl/fixed_td are cached and freed by
 *  inflate_free() which sets them to NULL (c14i), NEEDBITS returns 1 at EOF (CHECK_EOF), memzero() is memset() (c14e).  The game's
 *  copy differs from Info-ZIP's: it is C++ (`..\lib\inflate.cpp`), huft_build/huft_free come first (as in c10-c13, before c14 moved
 *  them), MESSAGE() calls are gone, and malloc()/free() are the game's allocator with a tag and the line (`"huft"`, 503 / 583).
 *  Built optimised (no `mov ebp,esp` frame in the original): verify_trek.py compiles this file with OPT_FLAGS.
 *
 *  The source text follows UnZip 5.32's inflate.c (version c15c, public domain), with the c15/c15b random-input checks and the DLL /
 *  reentrant-globals (`G.`) changes taken out.  Where the game's code differs from that text, the comment says so and gives the evidence. */

#include "platform.h"
#include "types.h"
#include <string.h>

/* the original calls inflate_dynamic() etc. from inflate_block(): no inline expansion of this file's functions (-oe would) */
#pragma inline_depth(0)

typedef unsigned char  uch;
typedef unsigned short ush;
typedef unsigned long  ulg;

/** Huffman code lookup table entry (inflate.h).  8 bytes: e, b, then the union at +4 [asm 0x1854b: two movsd per entry;
 *  0x18729: `sub eax,8` / `[eax+4]` in huft_free]: the game was built with 4-byte struct packing (-zp4), Watcom's default is 1. */
#pragma pack(4)
struct huft {
    uch e;                  /**< number of extra bits or operation */
    uch b;                  /**< number of bits in this code or subcode */
    union {
        ush n;              /**< literal, length base, or distance base */
        struct huft *t;     /**< pointer to next level of table */
    } v;
};
#pragma pack()

/* ---- what this file needs from the rest of the game (UnZip's globals live in lib\dounzip.cpp) ---- */
extern uch     *slide;      /**< DOS 0x1896cc: the 32K output window */
extern uch     *inptr;      /**< DOS 0x1896d0: next input byte */
extern int      incnt;      /**< DOS 0x1896d4: bytes left in the input buffer */
extern long     csize;      /**< DOS 0x1896dc: compressed bytes left in this entry */
int  readbyte(void);                                        /**< DOS 0x15890 (dounzip_15890): refills the input buffer */
int  flush(uch *rawbuf, ulg size, int unshrink);            /**< DOS 0x15908 (dounzip_15908): writes size bytes of the window */
void *sprite_alloc(unsigned size, const char *tag, const char *file, int line);   /**< DOS 0x276ec */
void  sprite_free(void *p, const char *file, int line);                          /**< DOS 0x27714 */

/* The game's allocator, with the line numbers of the original inflate.cpp [asm 0x18440: push 0x1f7; 0x1871f: push 0x247] */
#define MALLOC_HUFT(n)  sprite_alloc((n), "huft", "..\\lib\\inflate.cpp", 503)
#define FREE_HUFT(p)    sprite_free((p), "..\\lib\\inflate.cpp", 583)

#define WSIZE 0x8000
#define EOF (-1)
#define NEXTBYTE  (csize-- <= 0L ? EOF : (--incnt >= 0 ? (int)(*inptr++) : readbyte()))
#define FLUSH(w)  flush(slide, (ulg)(w), 0)

int huft_build(unsigned *b, unsigned n, unsigned s, ush *d, ush *e, struct huft **t, int *m);
int huft_free(struct huft *t);
int inflate_codes(struct huft *tl, struct huft *td, int bl, int bd);
int inflate_stored(void);
int inflate_fixed(void);
int inflate_dynamic(void);
int inflate_block(int *e);
int inflate(void);
int inflate_free(void);

/* ---- globals (DOS addresses) ---- */
unsigned wp;                        /**< DOS 0x18a5dc: current position in slide */
ulg bb;                             /**< DOS 0x18a5e0: bit buffer */
unsigned bk;                        /**< DOS 0x18a5e4: bits in bit buffer */
unsigned hufts;                     /**< DOS 0x18a5e8: track memory usage */
struct huft *fixed_tl = (struct huft *)NULL;   /**< DOS 0x18a5ec: literal table for fixed blocks (built once) */
struct huft *fixed_td;              /**< DOS 0x18a5f0 */
int fixed_bl, fixed_bd;             /**< DOS 0x18a5f4, 0x18a5f8 */

/* Tables for deflate from PKZIP's appnote.txt (DOS 0x102d6c..). */
static unsigned border[] = {    /* Order of the bit length code lengths */
        16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
static ush cplens[] = {         /* Copy lengths for literal codes 257..285 */
        3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
        35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258, 0, 0};
static ush cplext[] = {         /* Extra bits for literal codes 257..285 */
        0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
        3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0, 99, 99}; /* 99==invalid */
static ush cpdist[] = {         /* Copy offsets for distance codes 0..29 */
        1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
        257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145,
        8193, 12289, 16385, 24577};
static ush cpdext[] = {         /* Extra bits for distance codes */
        0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
        7, 7, 8, 8, 9, 9, 10, 10, 11, 11,
        12, 12, 13, 13};

/* And'ing with mask_bits[n] masks the lower n bits (DOS 0x102eac) */
ush mask_bits[] = {
    0x0000,
    0x0001, 0x0003, 0x0007, 0x000f, 0x001f, 0x003f, 0x007f, 0x00ff,
    0x01ff, 0x03ff, 0x07ff, 0x0fff, 0x1fff, 0x3fff, 0x7fff, 0xffff
};

#define NEEDBITS(n) {while(k<(n)){int c=NEXTBYTE;if(c==EOF)return 1;\
    b|=((ulg)c)<<k;k+=8;}}
#define DUMPBITS(n) {b>>=(n);k-=(n);}

static int lbits = 9;           /* bits in base literal/length lookup table */
static int dbits = 6;           /* bits in base distance lookup table */


/* If BMAX needs to be larger than 16, then h and x[] should be ulg. */
#define BMAX 16         /* maximum bit length of any code (16 for explode) */
#define N_MAX 288       /* maximum number of codes in any set */

static unsigned v[N_MAX];       /* values in order of bit length (static since c14c; DOS 0x1897dc) */

/** @brief Builds the multi-level Huffman decoding tables for a set of code lengths.
 *  @return 0 on success, 1 if the code set is incomplete (the tables are still built), 2 for invalid input, 3 if out of memory.
 *  @note [asm] DOS 0x18050 (inflate_18050). */
int huft_build(unsigned *b, unsigned n, unsigned s, ush *d, ush *e, struct huft **t, int *m)
/* b: code lengths in bits (all assumed <= BMAX); n: number of codes (assumed <= N_MAX); s: number of simple-valued codes (0..s-1);
   d: list of base values for non-simple codes; e: list of extra bits for non-simple codes; t: result: starting table;
   m: maximum lookup bits, returns actual */
{
  unsigned a;                   /* counter for codes of length k */
  unsigned c[BMAX+1];           /* bit length count table */
  unsigned el;                  /* length of EOB code (value 256) */
  unsigned f;                   /* i repeats in table every f entries */
  int g;                        /* maximum code length */
  int h;                        /* table level */
  register unsigned i;          /* counter, current code */
  register unsigned j;          /* counter */
  register int k;               /* number of bits in current code */
  int lx[BMAX+1];               /* memory for l[-1..BMAX-1] */
  int *l = lx+1;                /* stack of bits per table */
  register unsigned *p;         /* pointer into c[], b[], or v[] */
  register struct huft *q;      /* points to current table */
  struct huft r;                /* table entry for structure assignment */
  struct huft *u[BMAX];         /* table stack */
  register int w;               /* bits before this table == (l * h) */
  unsigned x[BMAX+1];           /* bit offsets, then code stack */
  unsigned *xp;                 /* pointer into x */
  int y;                        /* number of dummy codes added */
  unsigned z;                   /* number of entries in current table */


  /* Generate counts for each bit length */
  el = n > 256 ? b[256] : BMAX; /* set length of EOB code, if any */
  memset((char *)c, 0, sizeof(c));
  p = b;  i = n;
  do {
    c[*p]++; p++;               /* assume all entries <= BMAX */
  } while (--i);
  if (c[0] == n)                /* null input--all zero length codes */
  {
    *t = (struct huft *)NULL;
    *m = 0;
    return 0;
  }


  /* Find minimum and maximum length, bound *m by those */
  for (j = 1; j <= BMAX; j++)
    if (c[j])
      break;
  k = j;                        /* minimum code length */
  if ((unsigned)*m < j)
    *m = j;
  for (i = BMAX; i; i--)
    if (c[i])
      break;
  g = i;                        /* maximum code length */
  if ((unsigned)*m > i)
    *m = i;


  /* Adjust last length count to fill out codes, if needed */
  for (y = 1 << j; j < i; j++, y <<= 1)
    if ((y -= c[j]) < 0)
      return 2;                 /* bad input: more codes than bits */
  if ((y -= c[i]) < 0)
    return 2;
  c[i] += y;


  /* Generate starting offsets into the value table for each length */
  x[1] = j = 0;
  p = c + 1;  xp = x + 2;
  while (--i) {                 /* note that i == g from above */
    *xp++ = (j += *p++);
  }


  /* Make a table of values in order of bit lengths */
  p = b;  i = 0;
  do {
    if ((j = *p++) != 0)
      v[x[j]++] = i;
  } while (++i < n);


  /* Generate the Huffman codes and for each, make the table entries */
  x[0] = i = 0;                 /* first Huffman code is zero */
  p = v;                        /* grab values in bit order */
  h = -1;                       /* no tables yet--level -1 */
  w = l[-1] = 0;                /* no bits decoded yet */
  u[0] = (struct huft *)NULL;   /* just to keep compilers happy */
  q = (struct huft *)NULL;      /* ditto */
  z = 0;                        /* ditto */

  /* go through the bit lengths (k already is bits in shortest code) */
  for (; k <= g; k++)
  {
    a = c[k];
    while (a--)
    {
      /* here i is the Huffman code of length k bits for value *p */
      /* make tables up to required level */
      while (k > w + l[h])
      {
        w += l[h++];            /* add bits already decoded */

        /* compute minimum size table less than or equal to *m bits */
        z = (z = g - w) > (unsigned)*m ? *m : z;        /* upper limit */
        if ((f = 1 << (j = k - w)) > a + 1)     /* try a k-w bit table */
        {                       /* too few codes for k-w bit table */
          f -= a + 1;           /* deduct codes from patterns left */
          xp = c + k;
          while (++j < z)       /* try smaller tables up to z bits */
          {
            if ((f <<= 1) <= *++xp)
              break;            /* enough codes to use up j bits */
            f -= *xp;           /* else deduct codes from patterns */
          }
        }
        if ((unsigned)w + j > el && (unsigned)w < el)
          j = el - w;           /* make EOB code end at table */
        z = 1 << j;             /* table entries for j-bit table */
        l[h] = j;               /* set table size in stack */

        /* allocate and link in new table */
        if ((q = (struct huft *)MALLOC_HUFT((z + 1)*sizeof(struct huft))) ==
            (struct huft *)NULL)
        {
          if (h)
            huft_free(u[0]);
          return 3;             /* not enough memory */
        }
        hufts += z + 1;         /* track memory usage */
        *t = q + 1;             /* link to list for huft_free() */
        *(t = &(q->v.t)) = (struct huft *)NULL;
        u[h] = ++q;             /* table starts after link */

        /* connect to last table, if there is one */
        if (h)
        {
          x[h] = i;             /* save pattern for backing up */
          r.b = (uch)l[h-1];    /* bits to dump before this table */
          r.e = (uch)(16 + j);  /* bits in this table */
          r.v.t = q;            /* pointer to this table */
          j = (i & ((1 << w) - 1)) >> (w - l[h-1]);
          u[h-1][j] = r;        /* connect to last table */
        }
      }

      /* set up table entry in r */
      r.b = (uch)(k - w);
      if (p >= v + n)
        r.e = 99;               /* out of values--invalid code */
      else if (*p < s)
      {
        r.e = (uch)(*p < 256 ? 16 : 15);  /* 256 is end-of-block code */
        r.v.n = (ush)*p++;                /* simple code is just the value */
      }
      else
      {
        r.e = (uch)e[*p - s];   /* non-simple--look up in lists */
        r.v.n = d[*p++ - s];
      }

      /* fill code-like entries with r */
      f = 1 << (k - w);
      for (j = i >> w; j < z; j += f)
        q[j] = r;

      /* backwards increment the k-bit code i */
      for (j = 1 << (k - 1); i & j; j >>= 1)
        i ^= j;
      i ^= j;

      /* backup over finished tables */
      while ((i & ((1 << w) - 1)) != x[h])
        w -= l[--h];            /* don't need to update q */
    }
  }


  /* return actual size of base table */
  *m = l[0];


  /* Return true (1) if we were given an incomplete table */
  return y != 0 && g != 1;
}


/** @brief Frees the tables huft_build() made: a linked list through a dummy first entry of each table.
 *  @note [asm] DOS 0x18714 (inflate_18714). */
int huft_free(struct huft *t)
{
  register struct huft *p, *q;


  /* Go through linked list, freeing from the malloced (t[-1]) address. */
  p = t;
  while (p != (struct huft *)NULL)
  {
    q = (--p)->v.t;
    FREE_HUFT((void *)p);
    p = q;
  }
  return 0;
}


/** @brief Inflates (decompresses) the codes of one deflated block.
 *  @param tl,td literal/length and distance decoder tables.  @param bl,bd number of bits decoded by tl[] and td[].
 *  @return 0 at the end of the block, 1 on bad data or end of input.
 *  @note [asm] DOS 0x18744 (inflate_18744). */
int inflate_codes(struct huft *tl, struct huft *td, int bl, int bd)
{
  register unsigned e;  /* table entry flag/number of extra bits */
  unsigned n, d;        /* length and index for copy */
  unsigned w;           /* current window position */
  struct huft *t;       /* pointer to table entry */
  unsigned ml, md;      /* masks for bl and bd bits */
  register ulg b;       /* bit buffer */
  register unsigned k;  /* number of bits in bit buffer */


  /* make local copies of globals */
  b = bb;                       /* initialize bit buffer */
  k = bk;
  w = wp;                       /* initialize window position */


  /* inflate the coded data */
  ml = mask_bits[bl];           /* precompute masks for speed */
  md = mask_bits[bd];
  while (1)                     /* do until end of block */
  {
    NEEDBITS((unsigned)bl)
    if ((e = (t = tl + ((unsigned)b & ml))->e) > 16)
      do {
        if (e == 99)
          return 1;
        DUMPBITS(t->b)
        e -= 16;
        NEEDBITS(e)
      } while ((e = (t = t->v.t + ((unsigned)b & mask_bits[e]))->e) > 16);
    DUMPBITS(t->b)
    if (e == 16)                /* then it's a literal */
    {
      slide[w++] = (uch)t->v.n;
      if (w == WSIZE)
      {
        FLUSH(w);
        w = 0;
      }
    }
    else                        /* it's an EOB or a length */
    {
      /* exit if end of block */
      if (e == 15)
        break;

      /* get length of block to copy */
      NEEDBITS(e)
      n = t->v.n + ((unsigned)b & mask_bits[e]);
      DUMPBITS(e);

      /* decode distance of block to copy */
      NEEDBITS((unsigned)bd)
      if ((e = (t = td + ((unsigned)b & md))->e) > 16)
        do {
          if (e == 99)
            return 1;
          DUMPBITS(t->b)
          e -= 16;
          NEEDBITS(e)
        } while ((e = (t = t->v.t + ((unsigned)b & mask_bits[e]))->e) > 16);
      DUMPBITS(t->b)
      NEEDBITS(e)
      d = w - t->v.n - ((unsigned)b & mask_bits[e]);
      DUMPBITS(e)

      /* do the copy */
      do {
        n -= (e = (e = WSIZE - ((d &= WSIZE-1) > w ? d : w)) > n ? n : e);
        if (w - d >= e)         /* (this test assumes unsigned comparison) */
        {
          memcpy(slide + w, slide + d, e);
          w += e;
          d += e;
        }
        else                    /* do it slowly to avoid memcpy() overlap */
          do {
            slide[w++] = slide[d++];
          } while (--e);
        if (w == WSIZE)
        {
          FLUSH(w);
          w = 0;
        }
      } while (n);
    }
  }


  /* restore the globals from the locals */
  wp = w;                       /* restore global window pointer */
  bb = b;                       /* restore global bit buffer */
  bk = k;


  /* done */
  return 0;
}


/** @brief "Decompresses" a stored (type 0) block.
 *  @note [asm] DOS 0x18ca0 (inflate_18ca0). */
int inflate_stored(void)
{
  unsigned n;           /* number of bytes in block */
  unsigned w;           /* current window position */
  register ulg b;       /* bit buffer */
  register unsigned k;  /* number of bits in bit buffer */


  /* make local copies of globals */
  b = bb;                       /* initialize bit buffer */
  k = bk;
  w = wp;                       /* initialize window position */


  /* go to byte boundary */
  n = k & 7;
  DUMPBITS(n);


  /* get the length and its complement */
  NEEDBITS(16)
  n = ((unsigned)b & 0xffff);
  DUMPBITS(16)
  NEEDBITS(16)
  if (n != (unsigned)((~b) & 0xffff))
    return 1;                   /* error in compressed data */
  DUMPBITS(16)


  /* read and output the compressed data */
  while (n--)
  {
    NEEDBITS(8)
    slide[w++] = (uch)b;
    if (w == WSIZE)
    {
      FLUSH(w);
      w = 0;
    }
    DUMPBITS(8)
  }


  /* restore the globals from the locals */
  wp = w;                       /* restore global window pointer */
  bb = b;                       /* restore global bit buffer */
  bk = k;
  return 0;
}


static unsigned l[288];         /* length list for huft_build (static since c14c; DOS 0x189c5c) */

/** @brief Decompresses a block coded with the fixed Huffman codes (type 1); builds the fixed tables the first time.
 *  @note [asm] DOS 0x18ee0 (inflate_18ee0). */
int inflate_fixed(void)
{
  /* if first time, set up tables for fixed blocks */
  if (fixed_tl == (struct huft *)NULL)
  {
    int i;                /* temporary variable */

    /* literal table */
    for (i = 0; i < 144; i++)
      l[i] = 8;
    for (; i < 256; i++)
      l[i] = 9;
    for (; i < 280; i++)
      l[i] = 7;
    for (; i < 288; i++)          /* make a complete, but wrong code set */
      l[i] = 8;
    fixed_bl = 7;
    if ((i = huft_build(l, 288, 257, cplens, cplext,
                        &fixed_tl, &fixed_bl)) != 0)
    {
      fixed_tl = (struct huft *)NULL;
      return i;
    }

    /* distance table */
    for (i = 0; i < 30; i++)      /* make an incomplete code set */
      l[i] = 5;
    fixed_bd = 5;
    if ((i = huft_build(l, 30, 0, cpdist, cpdext,
                        &fixed_td, &fixed_bd)) > 1)
    {
      huft_free(fixed_tl);
      fixed_tl = (struct huft *)NULL;
      return i;
    }
  }

  /* decompress until an end-of-block code */
  return inflate_codes(fixed_tl, fixed_td,
                             fixed_bl, fixed_bd) != 0;
}


static unsigned ll[288+32];     /* literal/length and distance code lengths (static since c14c) */

/** @brief Decompresses a block coded with dynamic Huffman codes (type 2).
 *  @note [asm] DOS 0x19024 (inflate_19024).
 *  @note NEAR (similarity 0.90): same statements, calls and globals as the original; 10.0a allocates the registers differently in the
 *        NEEDBITS expansions (the original keeps NEXTBYTE's result in eax, the input pointer in edx) and spills one more dword
 *        (frame 0x30 against 0x2c).  The ll[] / local-static and declaration-order variants tried did not change it. */
int inflate_dynamic(void)
{
  int i;                /* temporary variables */
  unsigned j;
  unsigned l;           /* last length */
  unsigned m;           /* mask for bit lengths table */
  unsigned n;           /* number of lengths to get */
  struct huft *tl;      /* literal/length code table */
  struct huft *td;      /* distance code table */
  int bl;               /* lookup bits for tl */
  int bd;               /* lookup bits for td */
  unsigned nb;          /* number of bit length codes */
  unsigned nl;          /* number of literal/length codes */
  unsigned nd;          /* number of distance codes */
  register ulg b;       /* bit buffer */
  register unsigned k;  /* number of bits in bit buffer */


  /* make local bit buffer */
  b = bb;
  k = bk;


  /* read in table lengths */
  NEEDBITS(5)
  nl = 257 + ((unsigned)b & 0x1f);      /* number of literal/length codes */
  DUMPBITS(5)
  NEEDBITS(5)
  nd = 1 + ((unsigned)b & 0x1f);        /* number of distance codes */
  DUMPBITS(5)
  NEEDBITS(4)
  nb = 4 + ((unsigned)b & 0xf);         /* number of bit length codes */
  DUMPBITS(4)
  if (nl > 288 || nd > 32)              /* PKZIP_BUG_WORKAROUND */
    return 1;                   /* bad lengths */


  /* read in bit-length-code lengths */
  for (j = 0; j < nb; j++)
  {
    NEEDBITS(3)
    ll[border[j]] = (unsigned)b & 7;
    DUMPBITS(3)
  }
  for (; j < 19; j++)
    ll[border[j]] = 0;


  /* build decoding table for trees--single level, 7 bit lookup */
  bl = 7;
  if ((i = huft_build(ll, 19, 19, NULL, NULL, &tl, &bl)) != 0)
  {
    if (i == 1)
      huft_free(tl);
    return i;                   /* incomplete code set */
  }


  /* read in literal and distance code lengths */
  n = nl + nd;
  m = mask_bits[bl];
  i = l = 0;
  while ((unsigned)i < n)
  {
    NEEDBITS((unsigned)bl)
    j = (td = tl + ((unsigned)b & m))->b;
    DUMPBITS(j)
    j = td->v.n;
    if (j < 16)                 /* length of code in bits (0..15) */
      ll[i++] = l = j;          /* save last length in l */
    else if (j == 16)           /* repeat last length 3 to 6 times */
    {
      NEEDBITS(2)
      j = 3 + ((unsigned)b & 3);
      DUMPBITS(2)
      if ((unsigned)i + j > n)
        return 1;
      while (j--)
        ll[i++] = l;
    }
    else if (j == 17)           /* 3 to 10 zero length codes */
    {
      NEEDBITS(3)
      j = 3 + ((unsigned)b & 7);
      DUMPBITS(3)
      if ((unsigned)i + j > n)
        return 1;
      while (j--)
        ll[i++] = 0;
      l = 0;
    }
    else                        /* j == 18: 11 to 138 zero length codes */
    {
      NEEDBITS(7)
      j = 11 + ((unsigned)b & 0x7f);
      DUMPBITS(7)
      if ((unsigned)i + j > n)
        return 1;
      while (j--)
        ll[i++] = 0;
      l = 0;
    }
  }


  /* free decoding table for trees */
  huft_free(tl);


  /* restore the global bit buffer */
  bb = b;
  bk = k;


  /* build the decoding tables for literal/length and distance codes */
  /* c10-c13 form with the game's fprintf() messages taken out [asm 0x196e9: a non-zero result returns at once, tl is not freed;
     0x19720: the distance tree's result is not looked at, since PKZIP_BUG_WORKAROUND only sets i = 0 and the optimiser drops that] */
  bl = lbits;
  if ((i = huft_build(ll, nl, 257, cplens, cplext, &tl, &bl)) != 0)
  {
    return i;                   /* incomplete code set */
  }
  bd = dbits;
  if ((i = huft_build(ll + nl, nd, 0, cpdist, cpdext, &td, &bd)) != 0)
  {
    if (i == 1) {
      i = 0;                    /* PKZIP_BUG_WORKAROUND: an incomplete distance tree is used anyway */
    }
  }


  /* decompress until an end-of-block code */
  if (inflate_codes(tl, td, bl, bd))
    return 1;


  /* free the decoding tables, return */
  huft_free(tl);
  huft_free(td);
  return 0;
}


/** @brief Decompresses one deflated block of any type.  @param e set to the last-block flag.
 *  @return 0 on success, 2 for a bad block type, otherwise the block decoder's error.
 *  @note [asm] DOS 0x19784 (inflate_19784). */
int inflate_block(int *e)
{
  unsigned t;           /* block type */
  register ulg b;       /* bit buffer */
  register unsigned k;  /* number of bits in bit buffer */


  /* make local bit buffer */
  b = bb;
  k = bk;


  /* read in last block bit */
  NEEDBITS(1)
  *e = (int)b & 1;
  DUMPBITS(1)


  /* read in block type */
  NEEDBITS(2)
  t = (unsigned)b & 3;
  DUMPBITS(2)


  /* restore the global bit buffer */
  bb = b;
  bk = k;


  /* inflate that block type */
  if (t == 2)
    return inflate_dynamic();
  if (t == 0)
    return inflate_stored();
  if (t == 1)
    return inflate_fixed();


  /* bad block type */
  return 2;
}


/** @brief Decompresses a deflated entry into the window, flushing it as it fills.  @return 0 on success, else the block error.
 *  @note [asm] DOS 0x198f4 (inflate_198f4). */
int inflate(void)
{
  int e;                /* last block flag */
  int r;                /* result code */
  unsigned h;           /* maximum struct huft's malloc'ed */


  /* initialize window, bit buffer */
  wp = 0;
  bk = 0;
  bb = 0;


  /* decompress until the last block */
  h = 0;
  do {
    hufts = 0;
    if ((r = inflate_block(&e)) != 0)
      return r;
    if (hufts > h)
      h = hufts;
  } while (!e);


  /* flush out slide */
  FLUSH(wp);


  /* return success */
  return 0;
}


/** @brief Frees the cached fixed-code tables.
 *  @note [asm] DOS 0x1995c (inflate_1995c). */
int inflate_free(void)
{
  if (fixed_tl != (struct huft *)NULL)
  {
    huft_free(fixed_td);
    huft_free(fixed_tl);
    fixed_td = fixed_tl = (struct huft *)NULL;
  }
  return 0;
}
