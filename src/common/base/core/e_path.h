#ifndef COMMON_BASE_CORE_E_PATH_H
#define COMMON_BASE_CORE_E_PATH_H

char* MakeLegalFilename(char* szDest, const char* szSource);
char* ExtractFilename(char* szDest, const char* szSource);
void CollapsePath(char* sz);
char* AppendSlash(char* szDest, const char* szSource);
char* MakeRelativePath(char* szDest, const char* szSource, const char* szBase);
char* ExtractPath(char* szDest, const char* szSource);

#endif
