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
    unsigned short charAt(int pos) const;
    unsigned short* AddrAt(int pos);
    void appendNum(int num);
    int find(const unsigned short* str, int startPos) const;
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
