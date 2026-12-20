#ifndef TREK_LOADER_H
#define TREK_LOADER_H

struct Object;
struct PhaserData;

Object *loader_load_object_file(const char *filename);
PhaserData *loader_load_phaser_file(int id);
void *loader_load_phaser_map(int mode);

#endif
