#ifndef TARGET_GAME_SIMULATOR_UTILITY_STRINGBUFFER2_H
#define TARGET_GAME_SIMULATOR_UTILITY_STRINGBUFFER2_H

class StringBuffer2
{
public:
    StringBuffer2(unsigned short* mem, unsigned int capacity);
    int capacity() const;
    int length() const;
    void erase();
    void append(const unsigned short* str, int len);
    unsigned short* c_str() const;
    unsigned short* buffer();
    void copy(const unsigned short* str);
    void copy(const StringBuffer2& other);
    void append(const StringBuffer2& other, int len);
    int compare(const StringBuffer2& other) const;
    int compareNoCase(const StringBuffer2& other) const;
    int compareNoCase(const unsigned short* s2, int s2_len) const;
    unsigned short charAt(int pos) const;
    unsigned short* AddrAt(int pos);
    void toLower();
    void appendChar(unsigned short c);
    void appendNum(int num);
    int find(const unsigned short* str, int startPos) const;
    bool equals(const StringBuffer2& other) const;
    void appendNum(unsigned int num);
    void appendNum(long num);
    bool saveDebug(const char* fileName) const;
    void appendNum(int num, int digits);
    void assignDebug(const char* str);

private:
    unsigned short* fMem;
    unsigned int fCapacity;
};

template <int N>
class StackString2 : public StringBuffer2
{
public:
    StackString2() : StringBuffer2(fChars, N) {}
    StackString2(const unsigned short* str) : StringBuffer2(fChars, N) { append(str, -1); }

    StackString2& operator=(const StackString2& other)
    {
        copy(other);
        return *this;
    }

private:
    unsigned short fChars[N];
};

#endif
