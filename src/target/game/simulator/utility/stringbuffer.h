#ifndef TARGET_GAME_SIMULATOR_UTILITY_STRINGBUFFER_H
#define TARGET_GAME_SIMULATOR_UTILITY_STRINGBUFFER_H

#include <stddef.h>

class StringBuffer
{
public:
    StringBuffer(char* mem, unsigned int cap);
    int capacity() const;
    int length() const;
    void erase();
    void append(const char* str, int len);
    char* c_str() const;
    char* buffer();
    void copy(const char* str);
    void copy(const StringBuffer& other);
    void append(const StringBuffer& other, int len);
    int compare(const StringBuffer& other) const;
    int compareNoCase(const StringBuffer& other) const;
    int compareNoCase(const char* s2, int s2_len) const;
    char charAt(int pos) const;
    void toLower();
    void appendChar(char c);
    void appendNum(int num);
    int find(const char* str, int startPos) const;
    void assignDebug(const unsigned short* str);

private:
    char* fMem;
    unsigned int fCapacity;
};

// The length of a file path: every string of this length on the Wii is 260 characters on the PS2.
#if defined(EA_PLATFORM_REVOLUTION)
static const size_t kMaxPathLength = 1024;
#else
static const size_t kMaxPathLength = 260;
#endif

template <int N>
class StackString : public StringBuffer
{
public:
    StackString() : StringBuffer(fChars, N) {}
    StackString(const char* str) : StringBuffer(fChars, N) { append(str, -1); }
    StackString(const StringBuffer& other) : StringBuffer(fChars, N) { append(other, -1); }
    StackString(const StackString& other) : StringBuffer(fChars, N) { append(other, -1); }

    StackString& operator=(const StackString& other)
    {
        copy(other);
        return *this;
    }
    StackString& operator=(const StringBuffer& other)
    {
        copy(other);
        return *this;
    }

private:
    char fChars[N];
};

#endif
