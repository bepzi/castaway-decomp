#ifndef MSL_EXTRAS_H
#define MSL_EXTRAS_H
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

int stricmp(const char*, const char*);
int strnicmp(const char*, const char*, size_t);
char* strlwr(char*);

int strcmpi(const char*, const char*);
#ifdef __cplusplus
}
#endif
#endif
