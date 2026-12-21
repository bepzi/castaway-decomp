#include "target/game/simulator/utility/stringbuffer.h"
#include "common/base/stdio/ea_printf.h"
#include <string.h>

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
    if (str)
    {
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
        capacity();
        fMem[myLen + i] = 0;
    }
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
    int len = len1 > s2_len ? s2_len : len1;
    for (int i = 0; i < len; i++)
    {
        char c1 = *s1;
        char c2 = *s2;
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
        s2++;
        s1++;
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
