#ifndef COMMON_ENGINE_UTILITY_LOCATBIG_H
#define COMMON_ENGINE_UTILITY_LOCATBIG_H

int BIG_sizeofheader(const void* pBig);
char* BIG_locateentry(const void* bigfileptr, const char* name, int* entrynum, int* entryoffset, int* entrysize);
void* BIG_locatez(const void* bigfileptr, const char* name);
void* BIG_locate(const void* bigfileptr, const char* name);
void* BIG_locatesize(const void* bigfileptr, const char* name, int* entrysize);
void* BIG_locateindex(const void* bigfileptr, int entrynum);
void* BIG_locateindexsize(const void* bigfileptr, int entrynum, int* entrysize);
int BIG_count(const void* pBig);

#endif
