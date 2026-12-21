#ifndef COMMON_ENGINE_UTILITY_LOCATBIG_H
#define COMMON_ENGINE_UTILITY_LOCATBIG_H

int BIG_sizeofheader(const void* pBig);
char* BIG_locateentry(const void* bigfileptr, const char* name, int* entrynum, int* entryoffset, int* entrysize);
int BIG_count(const void* pBig);

#endif
