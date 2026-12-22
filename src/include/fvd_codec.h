#ifndef TREK_FVD_CODEC_H
#define TREK_FVD_CODEC_H

typedef struct FvfSettings FvfSettings;
typedef struct FvfChunk FvfChunk;

#ifdef __cplusplus
extern "C" {
#endif

long FvdInit(FvfSettings *settings);
long FvdClose(void);
long FvdProcessVideoFrame(FvfChunk *chunk, long *page);

#ifdef __cplusplus
}
#endif

#endif
