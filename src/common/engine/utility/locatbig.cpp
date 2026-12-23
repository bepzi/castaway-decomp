#include "common/engine/utility/locatbig.h"
#include <EABase/eabase.h>
#include <ctype.h>
#include <string.h>

#define BIG_BYTE(ptr, n) (((const unsigned char*)(ptr))[n])

enum BigType
{
    kBigTypeNone = 0,
    kBigTypeC0FB = 1,
    kBigTypeBIGF = 2,
    kBigTypeBIGDigit = 3
};

inline int BIG_type(const void* pBig)
{
    int type = kBigTypeNone;
    if ((unsigned int)((BIG_BYTE(pBig, 0) << 8) | BIG_BYTE(pBig, 1)) == 0xC0FB)
    {
        type = kBigTypeC0FB;
    }
    else
    {
        unsigned int magic =
            (BIG_BYTE(pBig, 0) << 24) | (BIG_BYTE(pBig, 1) << 16) | (BIG_BYTE(pBig, 2) << 8) | BIG_BYTE(pBig, 3);
        if (magic == 'BIGF')
        {
            type = kBigTypeBIGF;
        }
        else if ((magic & 0xFFFFFF00) == 'BIG\0')
        {
            type = kBigTypeBIGDigit;
        }
    }
    return type;
}

inline int BIG_headersize(const void* pBig)
{
    int size = 0;
    switch (BIG_type(pBig))
    {
        case kBigTypeC0FB:
            size = ((BIG_BYTE(pBig, 2) << 8) | BIG_BYTE(pBig, 3)) + 4;
            break;
        case kBigTypeBIGF:
        case kBigTypeBIGDigit:
            size = (BIG_BYTE(pBig, 12) << 24) | (BIG_BYTE(pBig, 13) << 16) | (BIG_BYTE(pBig, 14) << 8) |
                   BIG_BYTE(pBig, 15);
            break;
    }
    return size;
}

int BIG_sizeofheader(const void* pBig)
{
    int size = 0;
    switch (BIG_type(pBig))
    {
        case kBigTypeC0FB:
            size = ((BIG_BYTE(pBig, 2) << 8) | BIG_BYTE(pBig, 3)) + 4;
            break;
        case kBigTypeBIGF:
        case kBigTypeBIGDigit:
            size = (BIG_BYTE(pBig, 12) << 24) | (BIG_BYTE(pBig, 13) << 16) | (BIG_BYTE(pBig, 14) << 8) |
                   BIG_BYTE(pBig, 15);
            break;
    }
    return size;
}

static int BIG_debuginfo(const void* bigfileptr, int* version, unsigned int* datestamp)
{
    int infosize = 0;
    const char* venomptr = (const char*)bigfileptr + BIG_headersize(bigfileptr);
    if (((venomptr[-8] >= 'A' && venomptr[-8] <= 'Z') || (venomptr[-8] >= 'a' && venomptr[-8] <= 'z')) &&
        venomptr[-7] >= '0' && venomptr[-7] <= '9' && venomptr[-6] >= '0' && venomptr[-6] <= '9' &&
        venomptr[-5] >= '0' && venomptr[-5] <= '9')
    {
        infosize = 8;
        if (version)
        {
            *version = (venomptr[-7] - '0') * 100 + (venomptr[-6] - '0') * 10 + (venomptr[-5] - '0');
        }
        if (datestamp)
        {
            *datestamp = (BIG_BYTE(venomptr, -4) << 24) | (BIG_BYTE(venomptr, -3) << 16) |
                         (BIG_BYTE(venomptr, -2) << 8) | BIG_BYTE(venomptr, -1);
        }
    }
    return infosize;
}

inline unsigned int BIG_getsize(const unsigned char* p, int size)
{
    unsigned int value;
    if (size == 1)
    {
        value = p[0];
    }
    else if (size == 2)
    {
        value = (p[0] << 8) | p[1];
    }
    else if (size == 3)
    {
        value = (p[0] << 16) | (p[1] << 8) | p[2];
    }
    else if (size == 4)
    {
        const unsigned char* q = p;
        value = (q[0] << 24) | (q[1] << 16) | (q[2] << 8) | q[3];
    }
    else
    {
        value = 0;
    }
    return value;
}

inline unsigned int BIG_getoffset(const unsigned char* p, int size)
{
    unsigned int value;
    if (size <= 4)
    {
        value = BIG_getsize(p, size);
    }
    else
    {
        uint64_t big = ((uint64_t)BIG_getsize(p, size - 4) << 32) | BIG_getsize(p + (size - 4), 4);
        value = (unsigned int)big;
    }
    return value;
}

inline int BIG_stricmp(const char* a, const char* b)
{
    int d = tolower(*a) - tolower(*b);
    while (d == 0 && *a)
    {
        a++;
        b++;
        d = tolower(*a) - tolower(*b);
    }
    return d;
}

char* BIG_locateentryz(const void* bigfileptr, const char* name, int* entrynum, int* entryoffset, int* entrysize)
{
    int i = 0;
    int infosize = BIG_debuginfo(bigfileptr, NULL, NULL);
    const unsigned char* bigentry = (const unsigned char*)bigfileptr + 16;
    int sizeofoffset = 4;
    int sizeoflen = 4;
    unsigned char* hend = (unsigned char*)bigfileptr + BIG_headersize(bigfileptr) - infosize;

    switch (BIG_type(bigfileptr))
    {
        case kBigTypeBIGDigit:
            sizeofoffset = ((const char*)bigfileptr)[3] - '0';
            sizeoflen = sizeofoffset;
            if (sizeofoffset > 4)
            {
                sizeoflen = 4;
            }
            break;
        case kBigTypeC0FB:
            bigentry = (const unsigned char*)bigfileptr + 6;
            sizeofoffset = 3;
            sizeoflen = 3;
            break;
    }

    if (name)
    {
        while (bigentry < hend)
        {
            const char* bigentryname = (const char*)bigentry + sizeofoffset + sizeoflen;
            if (BIG_stricmp(bigentryname, name) == 0)
            {
                if (entryoffset)
                {
                    *entryoffset = BIG_getoffset(bigentry, sizeofoffset);
                }
                if (entrysize)
                {
                    *entrysize = BIG_getsize(bigentry + sizeofoffset, sizeoflen);
                }
                if (entrynum)
                {
                    *entrynum = i;
                }
                return (char*)bigentryname;
            }

            bigentry = (const unsigned char*)bigentryname + strlen(bigentryname) + 1;
            i++;
        }
    }
    else
    {
        while (bigentry < hend)
        {
            const char* bigentryname = (const char*)bigentry + sizeofoffset + sizeoflen;
            if (i == *entrynum)
            {
                if (entryoffset)
                {
                    *entryoffset = BIG_getoffset(bigentry, sizeofoffset);
                }
                if (entrysize)
                {
                    *entrysize = BIG_getsize(bigentry + sizeofoffset, sizeoflen);
                }
                return (char*)bigentryname;
            }

            bigentry = (const unsigned char*)bigentryname + strlen(bigentryname) + 1;
            i++;
        }
    }

    if (entryoffset)
    {
        *entryoffset = 0;
    }
    if (entrysize)
    {
        *entrysize = 0;
    }
    return NULL;
}

char* BIG_locateentry(const void* bigfileptr, const char* name, int* entrynum, int* entryoffset, int* entrysize)
{ return BIG_locateentryz(bigfileptr, name, entrynum, entryoffset, entrysize); }

int BIG_count(const void* pBig)
{
    int count = 0;
    switch (BIG_type(pBig))
    {
        case kBigTypeC0FB:
            count = (BIG_BYTE(pBig, 4) << 8) | BIG_BYTE(pBig, 5);
            break;
        case kBigTypeBIGF:
        case kBigTypeBIGDigit:
            count =
                (BIG_BYTE(pBig, 8) << 24) | (BIG_BYTE(pBig, 9) << 16) | (BIG_BYTE(pBig, 10) << 8) | BIG_BYTE(pBig, 11);
            break;
    }
    return count;
}
