#include "target/game/simulator/utility/stringbuffer.h"
#include "common/base/core/e_debug.h"
#include "common/base/stdio/ea_printf.h"
#include <string.h>
#include "common/base/core/wcharutil.h"

StringBuffer::StringBuffer(char* mem, unsigned int cap)
{
    fMem = mem;
    fCapacity = cap;
    erase();
}

int StringBuffer::capacity() const { return fCapacity; }

int StringBuffer::length() const { return strlen(fMem); }

void StringBuffer::erase() { *fMem = 0; }

void StringBuffer::append(const char* str, int len)
{
    if (!str)
    {
        return;
    }

    if (len < 0)
    {
        len = strlen(str);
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

char* StringBuffer::c_str() const { return fMem; }

char* StringBuffer::buffer() { return fMem; }

void StringBuffer::copy(const char* str)
{
    erase();
    append(str, -1);
}

void StringBuffer::copy(const StringBuffer& other)
{
    erase();
    append(other, -1);
}

void StringBuffer::append(const StringBuffer& other, int len) { append(other.c_str(), len); }

int StringBuffer::compare(const StringBuffer& other) const { return strcmp(c_str(), other.c_str()); }

int StringBuffer::compareNoCase(const StringBuffer& other) const
{ return compareNoCase(other.c_str(), other.length()); }

int StringBuffer::compareNoCase(const char* s2, int s2_len) const
{
    const char* s1 = c_str();
    int len1 = length();
    int len = len1;
    if (len > s2_len)
    {
        len = s2_len;
    }

    for (int i = 0; i < len; i++)
    {
        char c1 = s1[i];
        char c2 = s2[i];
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

char StringBuffer::charAt(int pos) const
{
    if (pos >= 0 && pos < length())
    {
        return (int)c_str()[pos];
    }
    return 0;
}

void StringBuffer::toLower()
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

void StringBuffer::appendChar(char c)
{
    char str[2];
    str[0] = c;
    str[1] = 0;
    append(str, -1);
}

void StringBuffer::appendNum(int num)
{
    char numStr[32];
    Sprintf(numStr, "%d", num);
    append(numStr, -1);
}

int StringBuffer::find(const char* str, int startPos) const
{
    int len = strlen(str);
    int max = length() - len + 1;
    for (int i = startPos; i < max; i++)
    {
        int j;
        for (j = 0; j < len; j++)
        {
            if (charAt(i + j) != str[j])
            {
                break;
            }
        }

        if (j == len)
        {
            return i;
        }
    }
    return -1;
}

void StringBuffer::assignDebug(const unsigned short* str)
{
    int len = ewcslen(str) + 1;
    char* s = new char[len];
    E_ASSERT(s);

    CopyWStringToCharStr(str, s, len);
    copy(s);
    delete[] s;
}
