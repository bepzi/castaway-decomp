#include "target/game/simulator/utility/stringbuffer2.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_filesystem.h"
#include <string.h>
#include "common/base/core/wcharutil.h"
#include "common/base/stdio/ea_printf.h"

StringBuffer2::StringBuffer2(unsigned short* mem, unsigned int capacity)
{
    fMem = mem;
    fCapacity = capacity;
    erase();
}

int StringBuffer2::capacity() const { return fCapacity; }

int StringBuffer2::length() const { return ewcslen(fMem); }

void StringBuffer2::erase() { fMem[0] = 0; }

void StringBuffer2::append(const unsigned short* str, int len)
{
    if (!str)
    {
        return;
    }

    if (len < 0)
    {
        len = ewcslen(str);
    }
    else
    {
        int srcLen;
        for (srcLen = 0; srcLen < len && str[srcLen] != 0; srcLen++) {}
        if (len > srcLen)
        {
            len = srcLen;
        }
    }

    int myLen = length();
    if (len + myLen >= capacity())
    {
        len = capacity() - myLen - 1;
    }

    int i;
    for (i = 0; i < len; i++)
    {
        fMem[myLen + i] = str[i];
    }
    E_VERIFY(myLen + i < capacity());
    fMem[myLen + i] = 0;
}

unsigned short* StringBuffer2::c_str() const { return fMem; }

unsigned short* StringBuffer2::buffer() { return fMem; }

void StringBuffer2::copy(const unsigned short* str)
{
    erase();
    append(str, -1);
}

void StringBuffer2::copy(const StringBuffer2& other)
{
    erase();
    append(other, -1);
}

void StringBuffer2::append(const StringBuffer2& other, int len) { append(other.c_str(), len); }

int StringBuffer2::compare(const StringBuffer2& other) const { return ewcscmp(c_str(), other.c_str()); }

int StringBuffer2::compareNoCase(const StringBuffer2& other) const
{ return compareNoCase(other.c_str(), other.length()); }

int StringBuffer2::compareNoCase(const unsigned short* s2, int s2_len) const
{
    const unsigned short* s1 = c_str();
    int len1 = length();
    int len = len1;
    if (len > s2_len)
    {
        len = s2_len;
    }

    for (int i = 0; i < len; i++)
    {
        unsigned short c1 = s1[i];
        unsigned short c2 = s2[i];
        if (c1 >= 'A' && c1 <= 'Z')
        {
            c1 += 'a' - 'A';
        }
        if (c2 >= 'A' && c2 <= 'Z')
        {
            c2 += 'a' - 'A';
        }

        int diff = c1 - c2;
        if (diff)
        {
            return diff;
        }
    }
    return len1 - s2_len;
}

unsigned short StringBuffer2::charAt(int pos) const
{
    if (pos >= 0 && pos < length())
    {
        return c_str()[pos];
    }
    return 0;
}

unsigned short* StringBuffer2::AddrAt(int pos)
{
    if (pos >= 0 && pos < length())
    {
        return &c_str()[pos];
    }
    return NULL;
}

void StringBuffer2::toLower()
{
    int len = length();
    for (int i = 0; i < len; i++)
    {
        if (fMem[i] >= 'A' && fMem[i] <= 'Z')
        {
            fMem[i] += 'a' - 'A';
        }
    }
}

void StringBuffer2::appendChar(unsigned short c)
{
    unsigned short str[2];
    str[0] = c;
    str[1] = 0;
    append(str, -1);
}

static const int kMaxNumberLength = 32;

void StringBuffer2::appendNum(int num)
{
    char numStr[kMaxNumberLength];
    unsigned short numStr2[kMaxNumberLength];
    Sprintf(numStr, "%d", num);
    CopyCharStrToWString(numStr, numStr2, kMaxNumberLength);
    append(numStr2, -1);
}

int StringBuffer2::find(const unsigned short* str, int startPos) const
{
    int len = ewcslen(str);
    int max = length() - len + 1;
    for (int i = startPos; i < max; i++)
    {
        bool found = true;
        for (int j = 0; j < len; j++)
        {
            unsigned short c1 = charAt(i + j);
            if (c1 != str[j])
            {
                found = false;
                break;
            }
        }

        if (found)
        {
            return i;
        }
    }
    return -1;
}

bool StringBuffer2::equals(const StringBuffer2& other) const { return compare(other) == 0; }

void StringBuffer2::appendNum(unsigned int num)
{
    char numStr[kMaxNumberLength];
    unsigned short numStr2[kMaxNumberLength];
    Sprintf(numStr, "%u", num);
    CopyCharStrToWString(numStr, numStr2, kMaxNumberLength);
    append(numStr2, -1);
}

void StringBuffer2::appendNum(long num)
{
    char numStr[kMaxNumberLength];
    unsigned short numStr2[kMaxNumberLength];
    Sprintf(numStr, "%ld", num);
    CopyCharStrToWString(numStr, numStr2, kMaxNumberLength);
    append(numStr2, -1);
}

bool StringBuffer2::saveDebug(const char* fileName) const
{
    FILE* pFile = efopen(fileName, "wb");
    if (!pFile)
    {
        return false;
    }

    fwrite(c_str(), sizeof(unsigned short), length(), pFile);
    efclose(pFile);
    return true;
}

void StringBuffer2::appendNum(int num, int digits)
{
    char format[kMaxNumberLength];
    char numStr[kMaxNumberLength];
    unsigned short numStr2[kMaxNumberLength];
    Sprintf(format, "%%0%dd", digits);
    Sprintf(numStr, format, num);
    CopyCharStrToWString(numStr, numStr2, kMaxNumberLength);
    append(numStr2, -1);
}

void StringBuffer2::assignDebug(const char* str)
{
    int len = strlen(str) + 1;
    unsigned short* s = new unsigned short[len];
    E_ASSERT(s);

    CopyCharStrToWString(str, s, len);
    copy(s);
    delete[] s;
}
