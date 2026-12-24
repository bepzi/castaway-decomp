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
    void insert_str(size_t pos, const unsigned short* s, size_t slen);
    void replace_str(size_t xlen, size_t pos, const unsigned short* s, size_t slen);
    int compare_str(size_t pos, const unsigned short* str, size_t slen, size_t strlen) const;
    size_t find_str(const unsigned short* s, size_t pos, size_t len) const;
    size_t rfind_str(const unsigned short* s, size_t pos, size_t len) const;
    size_t find_first_of_str(const unsigned short* s, size_t pos, size_t len) const;
    size_t find_last_of_str(const unsigned short* s, size_t pos, size_t len) const;
    size_t find_first_not_of_str(const unsigned short* s, size_t pos, size_t len) const;
    size_t find_last_not_of_str(const unsigned short* s, size_t pos, size_t len) const;
    BString2();
    BString2(size_t size, capacity cap);
    BString2(const BString2& str, size_t pos = 0, size_t n = NPOS);
    BString2(const unsigned short* s, size_t rlen, size_t xlen);
    BString2(const unsigned short* s, size_t n);
    BString2(const unsigned short* s);
    BString2(unsigned short c, size_t rep);
    ~BString2();

    BString2& operator=(const BString2& str);
    BString2& operator=(const unsigned short* s);
    BString2& operator=(unsigned short c);
    BString2& operator+=(const BString2& rhs);
    BString2& operator+=(const unsigned short* s);
    BString2& operator+=(unsigned short c);

    BString2& append(const BString2& str, size_t pos = 0, size_t n = NPOS);
    BString2& append(const unsigned short* s, size_t n);
    BString2& append(const unsigned short* s);
    BString2& append(unsigned short c, size_t rep = 1);
    BString2& assign(const BString2& str, size_t pos = 0, size_t n = NPOS);
    BString2& assign(const unsigned short* s, size_t n);
    BString2& assign(const unsigned short* s);
    BString2& assign(unsigned short c, size_t rep = 1);
    BString2& insert(size_t pos1, const BString2& str, size_t pos2 = 0, size_t n = NPOS);
    BString2& insert(size_t pos, const unsigned short* s, size_t n);
    BString2& insert(size_t pos, const unsigned short* s);
    BString2& insert(size_t pos, unsigned short c, size_t rep = 1);
    BString2& erase(size_t pos = 0, size_t n = NPOS);
    BString2& replace(size_t pos1, size_t n1, const BString2& str, size_t pos2 = 0, size_t n2 = NPOS);
    BString2& replace(size_t pos, size_t n1, const unsigned short* s, size_t n2);
    BString2& replace(size_t pos, size_t n1, const unsigned short* s);
    BString2& replace(size_t pos, size_t n, unsigned short c, size_t rep = 1);
    void put_at(size_t pos, unsigned short c);
    unsigned short& operator[](size_t pos);
    unsigned short* c_str() const;
    void resize(size_t n, unsigned short c);
    void resize(size_t n);
    void reserve(size_t n);
    size_t copy(unsigned short* s, size_t n, size_t pos = 0) const;
    size_t find(const BString2& str, size_t pos = 0) const;
    size_t find(const unsigned short* s, size_t pos, size_t n) const;
    size_t find(const unsigned short* s, size_t pos = 0) const;
    size_t find(unsigned short c, size_t pos = 0) const;
    size_t rfind(const BString2& str, size_t pos = NPOS) const;
    size_t rfind(const unsigned short* s, size_t pos, size_t n) const;
    size_t rfind(const unsigned short* s, size_t pos = NPOS) const;
    size_t rfind(unsigned short c, size_t pos = NPOS) const;
    size_t find_first_of(const BString2& str, size_t pos = 0) const;
    size_t find_first_of(const unsigned short* s, size_t pos, size_t n) const;
    size_t find_first_of(const unsigned short* s, size_t pos = 0) const;
    size_t find_first_of(unsigned short c, size_t pos = 0) const;
    size_t find_last_of(const BString2& str, size_t pos = NPOS) const;
    size_t find_last_of(const unsigned short* s, size_t pos, size_t n) const;
    size_t find_last_of(const unsigned short* s, size_t pos = NPOS) const;
    size_t find_last_of(unsigned short c, size_t pos = NPOS) const;
    size_t find_first_not_of(const BString2& str, size_t pos = 0) const;
    size_t find_first_not_of(const unsigned short* s, size_t pos, size_t n) const;
    size_t find_first_not_of(const unsigned short* s, size_t pos = 0) const;
    size_t find_first_not_of(unsigned short c, size_t pos = 0) const;
    size_t find_last_not_of(const BString2& str, size_t pos = NPOS) const;
    size_t find_last_not_of(const unsigned short* s, size_t pos, size_t n) const;
    size_t find_last_not_of(const unsigned short* s, size_t pos = NPOS) const;
    size_t find_last_not_of(unsigned short c, size_t pos = NPOS) const;
    BString2 substr(size_t pos = 0, size_t n = NPOS) const;
    int compare(const BString2& str, size_t pos = 0, size_t n = NPOS) const;
    int compare(const unsigned short* s, size_t pos, size_t n) const;
    int compare(const unsigned short* s, size_t pos = 0) const;
    int compare(unsigned short c, size_t pos = 0, size_t rep = 1) const;

    bool operator==(const BString2& str) const;
    bool operator!=(const BString2& str) const;
    bool operator<(const BString2& str) const;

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
    void delete_ptr();
    static void throwlength();
    static void throwrange();
    static unsigned short eos();
    basic_string_ref2();
    basic_string_ref2(size_t size, capacity cap);
    basic_string_ref2(const BString2& str, size_t pos, size_t rlen);
    basic_string_ref2(const unsigned short* s, size_t rlen, size_t xlen);
    basic_string_ref2(const unsigned short* s, size_t n);
    basic_string_ref2(const unsigned short* s);
    basic_string_ref2(unsigned short c, size_t rep);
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
    static bool eq(const unsigned short& a, const unsigned short& b);
    static bool ne(const unsigned short& a, const unsigned short& b);
};

bool operator==(const unsigned short* lhs, const BString2& rhs);
bool operator==(unsigned short lhs, const BString2& rhs);
bool operator==(const BString2& lhs, const unsigned short* rhs);
bool operator==(const BString2& lhs, unsigned short rhs);
bool operator!=(const unsigned short* lhs, const BString2& rhs);
bool operator!=(unsigned short lhs, const BString2& rhs);
bool operator!=(const BString2& lhs, const unsigned short* rhs);
bool operator!=(const BString2& lhs, unsigned short rhs);
bool operator<(const unsigned short* lhs, const BString2& rhs);
bool operator<(unsigned short lhs, const BString2& rhs);
bool operator<(const BString2& lhs, const unsigned short* rhs);
bool operator<(const BString2& lhs, unsigned short rhs);
bool operator>(const unsigned short* lhs, const BString2& rhs);
bool operator>(unsigned short lhs, const BString2& rhs);
bool operator>(const BString2& lhs, const unsigned short* rhs);
bool operator>(const BString2& lhs, unsigned short rhs);
bool operator<=(const unsigned short* lhs, const BString2& rhs);
bool operator<=(unsigned short lhs, const BString2& rhs);
bool operator<=(const BString2& lhs, const unsigned short* rhs);
bool operator<=(const BString2& lhs, unsigned short rhs);
bool operator>=(const unsigned short* lhs, const BString2& rhs);
bool operator>=(unsigned short lhs, const BString2& rhs);
bool operator>=(const BString2& lhs, const unsigned short* rhs);
bool operator>=(const BString2& lhs, unsigned short rhs);

BString2 operator+(const BString2& lhs, const BString2& rhs);
BString2 operator+(const unsigned short* lhs, const BString2& rhs);
BString2 operator+(unsigned short lhs, const BString2& rhs);
BString2 operator+(const BString2& lhs, const unsigned short* rhs);
BString2 operator+(const BString2& lhs, unsigned short rhs);

#endif
