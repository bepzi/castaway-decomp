#ifndef COMMON_BASE_CORE_WCHARUTIL_H
#define COMMON_BASE_CORE_WCHARUTIL_H

#include <stddef.h>

inline bool IsSpaceW(unsigned short c) { return c == L' ' || (c >= L'\t' && c <= L'\r'); }
size_t ewcslen(const unsigned short* s);
int ewcscmp(const unsigned short* a, const unsigned short* b);
unsigned short* ewcscpy(unsigned short* out, const unsigned short* in);
unsigned short* ewcsncpy(unsigned short* dst, const unsigned short* src, size_t n);
int ewcsncmp(const unsigned short* a, const unsigned short* b, size_t n);
const unsigned short* ewcschr(const unsigned short* s, unsigned short c);
unsigned short* ewcsstr(const unsigned short* s, const unsigned short* pattern);
const unsigned short* ewcscat(unsigned short* out, const unsigned short* in);
size_t IntToWString(int value, unsigned short* outBuff, size_t outBuffSize, int width);
size_t FloatToWString(float fValue, unsigned short* outBuff, size_t outBuffSize);
size_t CopyCharStrToWString(const char* pIn, unsigned short* pOut, size_t nMax);
size_t CopyWStringToCharStr(const unsigned short* pIn, char* pOut, size_t nMax);

#endif
