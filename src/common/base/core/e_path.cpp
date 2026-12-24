#include "common/base/core/e_path.h"
#include <ctype.h>
#include <string.h>

static const int kMaxPathLength = 128;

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

void CollapsePath(char* sz)
{
    char* pDest = sz;
    char* pRoot = sz;
    const char* p = sz;
    while (*p)
    {
        if (p[0] == '.' && p[1] == '/')
        {
            p += 2;
        }
        else if (p[0] == '.' && p[1] == '.' && p[2] == '/')
        {
            p += 3;
            if (pDest > pRoot)
            {
                pDest--;
                while (pDest > pRoot && pDest[-1] != '/')
                {
                    pDest--;
                }
            }
            else
            {
                *pDest++ = '.';
                *pDest++ = '.';
                *pDest++ = '/';
                pRoot = pDest;
            }
        }
        else
        {
            while (*p && *p != '/')
            {
                *pDest++ = *p++;
            }
            if (*p == '/')
            {
                *pDest++ = *p++;
            }
        }
    }
    *pDest = 0;
    if (pDest > sz && pDest[-1] == '/')
    {
        pDest[-1] = 0;
    }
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

char* MakeRelativePath(char* szDest, const char* szSource, const char* szBase)
{
    char szPath[kMaxPathLength];
    char szBasePath[kMaxPathLength];
    strcpy(szPath, szSource);
    ConvertToForwardSlashes(szPath);
    AppendSlash(szBasePath, szBase);

    const char* pPath = szPath;
    const char* pBase = szBasePath;
    for (int i = 0; szPath[i] && tolower(szPath[i]) == tolower(szBasePath[i]); i++)
    {
        if (szPath[i] == '/')
        {
            pPath = &szPath[i + 1];
            pBase = &szBasePath[i + 1];
        }
    }

    char* pDest = szDest;
    const char* p = pBase;
    while ((p = strchr(p, '/')) != NULL)
    {
        *pDest++ = '.';
        *pDest++ = '.';
        *pDest++ = '/';
        p++;
    }
    strcpy(pDest, pPath);
    return szDest;
}

char* ExtractPath(char* szDest, const char* szSource)
{
    if (szDest != szSource)
    {
        strcpy(szDest, szSource);
    }
    ConvertToForwardSlashes(szDest);

    char* pSlash = strrchr(szDest, '/');
    if (pSlash)
    {
        pSlash[1] = 0;
        return szDest;
    }
    return strcpy(szDest, "./");
}
