#ifndef TARGET_GAME_SIMULATOR_UTILITY_BSTRING2_H
#define TARGET_GAME_SIMULATOR_UTILITY_BSTRING2_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"
#include "target/game/simulator/utility/bstring.h"

class BString2;
class basic_string_ref2;

class BString2
{
public:
    void* operator new(size_t size) { return MainHeap()->MallocWrapper(size, 0); }
    void delete_ref();
    size_t ref_count() const;
    unsigned short* point();
    size_t& len();
    unsigned short get_at(size_t pos) const;
    unsigned short* data() const;
    unsigned short operator[](size_t pos) const;
    static unsigned short eos();
    void assign_str(const unsigned short* s, size_t slen);
    void append_str(const unsigned short* s, size_t slen);
    void replace_str(size_t xlen, size_t pos, const unsigned short* s, size_t slen);
    int compare_str(size_t pos, const unsigned short* str, size_t slen, size_t strlen) const;
    size_t find_str(const unsigned short* s, size_t pos, size_t len) const;
    BString2();
    BString2(const BString2& str, size_t pos = 0, size_t n = -1);
    BString2(const unsigned short* s, size_t rlen, size_t xlen);
    BString2(const unsigned short* s, size_t n);
    BString2(const unsigned short* s);
    ~BString2();

    BString2& operator=(const BString2& str);
    BString2& operator=(const unsigned short* s);
    BString2& operator+=(const BString2& rhs);
    BString2& operator+=(const unsigned short* s);

    BString2& append(const BString2& str, size_t pos = 0, size_t n = -1);
    BString2& append(const unsigned short* s);
    BString2& assign(const BString2& str, size_t pos = 0, size_t n = -1);
    BString2& assign(const unsigned short* s);
    BString2& erase(size_t pos = 0, size_t n = -1);
    BString2& replace(size_t pos1, size_t n1, const BString2& str, size_t pos2 = 0, size_t n2 = -1);
    BString2& replace(size_t pos, size_t n1, const unsigned short* s);
    BString2& replace(size_t pos, size_t n, unsigned short c, size_t rep);
    unsigned short& operator[](size_t pos);
    unsigned short* c_str() const;
    size_t find(const BString2& str, size_t pos) const;
    size_t find(unsigned short c, size_t pos) const;
    BString2 substr(size_t pos = 0, size_t n = -1) const;
    int compare(const BString2& str, size_t pos = 0, size_t n = -1) const;
    int compare(const unsigned short* s, size_t pos) const;

    bool operator==(const BString2& str) const;
    bool operator!=(const BString2& str) const;

    size_t length() const;
    size_t reserve() const;
    BString2& assignDebug(const char* s);
    void operator delete(void* p) { MainHeap()->Free(p); }
    size_t size() const { return length(); }

    bool empty() const { return length() == 0; }

    static basic_string_ref2 defaultReference;
    static BString2 s_empty;

private:
    basic_string_ref2* reference;
};

class basic_string_ref2
{
public:
    static unsigned short* allocate(size_t n);
    void delete_ptr();
    static void throwlength();
    static void throwrange();
    static unsigned short eos();
    basic_string_ref2();
    basic_string_ref2(const BString2& str, size_t pos, size_t rlen);
    basic_string_ref2(const unsigned short* s, size_t rlen, size_t xlen);
    basic_string_ref2(const unsigned short* s, size_t n);
    basic_string_ref2(const unsigned short* s);
    ~basic_string_ref2();

    friend class BString2;

private:
    unsigned short* ptr;
    size_t len;
    size_t res;
    size_t count;
};

struct string_wchar_baggage
{
    static unsigned short eos();
    static void assign(unsigned short& a, const unsigned short& b);
    static unsigned short* copy(unsigned short* dst, const unsigned short* src, size_t n);
    static size_t length(const unsigned short* s);
    static int compare(const unsigned short* a, const unsigned short* b, size_t n);
    static bool ne(const unsigned short& a, const unsigned short& b);
};

BString2 operator+(const BString2& lhs, unsigned short rhs);

#endif
