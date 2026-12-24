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

static const unsigned int kMagicC0FB = 0xC0FB;
static const int kEntriesOffsetC0FB = 6;
static const int kEntriesOffsetBIG = 16;
static const int kInfoSize = 8;

inline unsigned int BIG_getsize(const void* p, int size)
{
    if (size == 1)
    {
        return BIG_BYTE(p, 0);
    }
    else if (size == 2)
    {
        return (BIG_BYTE(p, 0) << 8) | BIG_BYTE(p, 1);
    }
    else if (size == 3)
    {
        return (BIG_BYTE(p, 0) << 16) | (BIG_BYTE(p, 1) << 8) | BIG_BYTE(p, 2);
    }
    else if (size == 4)
    {
        return (BIG_BYTE(p, 0) << 24) | (BIG_BYTE(p, 1) << 16) | (BIG_BYTE(p, 2) << 8) | BIG_BYTE(p, 3);
    }

    return 0;
}

static int BIG_type(const void* pBig)
{
    int type = kBigTypeNone;
    if (BIG_getsize(pBig, 2) == kMagicC0FB)
    {
        type = kBigTypeC0FB;
    }
    else
    {
        unsigned int magic = BIG_getsize(pBig, 4);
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

int BIG_sizeofheader(const void* pBig)
{
    int size = 0;
    switch (BIG_type(pBig))
    {
        case kBigTypeC0FB:
            size = BIG_getsize((const unsigned char*)pBig + 2, 2) + 4;
            break;

        case kBigTypeBIGF:
        case kBigTypeBIGDigit:
            size = BIG_getsize((const unsigned char*)pBig + 12, 4);
            break;
    }

    return size;
}

static int BIG_debuginfo(const void* bigfileptr, int* version, unsigned int* datestamp)
{
    int infosize = 0;
    const char* venomptr = (const char*)bigfileptr + BIG_sizeofheader(bigfileptr) - kInfoSize;

    if (((venomptr[0] >= 'A' && venomptr[0] <= 'Z') || (venomptr[0] >= 'a' && venomptr[0] <= 'z')) &&
        (venomptr[1] >= '0' && venomptr[1] <= '9') && (venomptr[2] >= '0' && venomptr[2] <= '9') &&
        (venomptr[3] >= '0' && venomptr[3] <= '9'))
    {
        infosize = kInfoSize;
        if (version)
        {
            *version = (venomptr[1] - '0') * 100 + (venomptr[2] - '0') * 10 + (venomptr[3] - '0');
        }
        if (datestamp)
        {
            *datestamp = BIG_getsize(venomptr + 4, 4);
        }
    }

    return infosize;
}

inline uint64_t BIG_getoffset(const unsigned char* p, int size)
{
    if (size <= 4)
    {
        return BIG_getsize(p, size);
    }

    return ((uint64_t)BIG_getsize(p, size - 4) << 32) | BIG_getsize(p + (size - 4), 4);
}

inline int BIG_stricmp(const char* a, const char* b)
{
    int d = tolower(*a) - tolower(*b);
    while (d == 0 && *a)
    {
        b++;
        a++;
        d = tolower(*a) - tolower(*b);
    }

    return d;
}

char* BIG_locateentryz(const void* bigfileptr, const char* name, int* entrynum, int* entryoffset, int* entrysize)
{
    int i = 0;
    int infosize = BIG_debuginfo(bigfileptr, NULL, NULL);
    const unsigned char* bigentry = (const unsigned char*)bigfileptr + kEntriesOffsetBIG;
    int sizeofoffset = 4;
    int sizeoflen = 4;
    unsigned char* hend = (unsigned char*)bigfileptr + BIG_sizeofheader(bigfileptr) - infosize;

    switch (BIG_type(bigfileptr))
    {
        case kBigTypeBIGF:
            break;

        case kBigTypeBIGDigit:
            sizeofoffset = ((const char*)bigfileptr)[3] - '0';
            sizeoflen = sizeofoffset;
            if (sizeofoffset > 4)
            {
                sizeoflen = 4;
            }
            break;

        case kBigTypeC0FB:
            bigentry = (const unsigned char*)bigfileptr + kEntriesOffsetC0FB;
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

void* BIG_locatez(const void* bigfileptr, const char* name)
{
    int offset;
    if (!BIG_locateentryz(bigfileptr, name, NULL, &offset, NULL))
    {
        return NULL;
    }
    return (char*)bigfileptr + offset;
}

void* BIG_locate(const void* bigfileptr, const char* name)
{
    int offset;
    if (!BIG_locateentry(bigfileptr, name, NULL, &offset, NULL))
    {
        return NULL;
    }
    return (char*)bigfileptr + offset;
}

void* BIG_locatesize(const void* bigfileptr, const char* name, int* entrysize)
{
    int offset;
    if (!BIG_locateentry(bigfileptr, name, NULL, &offset, entrysize))
    {
        return NULL;
    }
    return (char*)bigfileptr + offset;
}

void* BIG_locateindex(const void* bigfileptr, int entrynum)
{
    int offset;
    if (!BIG_locateentry(bigfileptr, NULL, &entrynum, &offset, NULL))
    {
        return NULL;
    }
    return (char*)bigfileptr + offset;
}

void* BIG_locateindexsize(const void* bigfileptr, int entrynum, int* entrysize)
{
    int offset;
    if (!BIG_locateentry(bigfileptr, NULL, &entrynum, &offset, entrysize))
    {
        return NULL;
    }
    return (char*)bigfileptr + offset;
}

int BIG_count(const void* pBig)
{
    int count = 0;
    switch (BIG_type(pBig))
    {
        case kBigTypeC0FB:
            count = BIG_getsize((const unsigned char*)pBig + 4, 2);
            break;

        case kBigTypeBIGF:
        case kBigTypeBIGDigit:
            count = BIG_getsize((const unsigned char*)pBig + 8, 4);
            break;
    }

    return count;
}
