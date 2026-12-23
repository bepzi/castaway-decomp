#include "common/base/core/e_path.h"
#include <string.h>

char* MakeLegalFilename(char* szDest, const char* szSource)
{
    char* pDest = szDest;
    for (; *szSource; szSource++, pDest++)
    {
        switch (*szSource)
        {
            case '"':
            case '#':
            case '*':
            case '/':
            case ':':
            case '<':
            case '>':
            case '?':
            case '\\':
            case '|':
                *pDest = '_';
                break;
            default:
                *pDest = *szSource;
                break;
        }
    }
    // POTENTIAL RETAIL BUG: the copy isn't terminated
    return szDest;
}

static inline void ConvertToForwardSlashes(char* sz)
{
    for (char* p = strchr(sz, '\\'); p; p = strchr(p, '\\'))
    {
        *p = '/';
    }
}

char* ExtractFilename(char* szDest, const char* szSource)
{
    if (szDest != szSource)
    {
        strcpy(szDest, szSource);
    }
    ConvertToForwardSlashes(szDest);

    char* pSlash = strrchr(szDest, '/');
    if (!pSlash && !(pSlash = strrchr(szDest, ':')))
    {
        return szDest;
    }
    return strcpy(szDest, szSource + (pSlash - szDest) + 1);
}

char* AppendSlash(char* szDest, const char* szSource)
{
    if (szDest != szSource)
    {
        strcpy(szDest, szSource);
    }
    ConvertToForwardSlashes(szDest);

    int len = strlen(szDest);
    if (len && szDest[len - 1] != '/')
    {
        strcat(szDest, "/");
    }
    return szDest;
}
