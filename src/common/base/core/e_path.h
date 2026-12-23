#ifndef COMMON_BASE_CORE_E_PATH_H
#define COMMON_BASE_CORE_E_PATH_H

char* MakeLegalFilename(char* szDest, const char* szSource);
char* ExtractFilename(char* szDest, const char* szSource);
char* AppendSlash(char* szDest, const char* szSource);

#endif
