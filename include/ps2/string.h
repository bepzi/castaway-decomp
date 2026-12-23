#ifndef PS2_STRING_H
#define PS2_STRING_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void* memcpy(void*, const void*, size_t);
void* memset(void*, int, size_t);
void* memmove(void*, const void*, size_t);
int memcmp(const void*, const void*, size_t);
void* memchr(const void*, int, size_t);

char* strcpy(char*, const char*);
char* strncpy(char*, const char*, size_t);
char* strcat(char*, const char*);
char* strncat(char*, const char*, size_t);
int strcmp(const char*, const char*);
int strncmp(const char*, const char*, size_t);
char* strchr(const char*, int);
char* strrchr(const char*, int);
char* strstr(const char*, const char*);
size_t strlen(const char*);

int stricmp(const char*, const char*);
int strnicmp(const char*, const char*, size_t);
char* strlwr(char*);
char* strupr(char*);

#define strcmpi stricmp

#ifdef __cplusplus
}
#endif

#endif
