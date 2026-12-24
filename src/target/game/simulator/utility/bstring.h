#ifndef TARGET_GAME_SIMULATOR_UTILITY_BSTRING_H
#define TARGET_GAME_SIMULATOR_UTILITY_BSTRING_H

#include "common/base/e_standard_heap.h"
#include <stddef.h>

class BString;
class basic_string_ref;

static const size_t NPOS = (size_t)-1;

enum capacity
{
    default_size,
    reserve
};

class BString
{
public:
    static bool IsHeapInitialized();
    void delete_ref();
    size_t ref_count() const;
    char* point();
    size_t& len();
    char get_at(size_t pos) const;
    char* data() const;
    char operator[](size_t pos) const;
    static char eos();
    void assign_str(const char* s, size_t slen);
    void append_str(const char* s, size_t slen);
    void insert_str(size_t pos, const char* s, size_t slen);
    void replace_str(size_t xlen, size_t pos, const char* s, size_t slen);
    int compare_str(size_t pos, const char* str, size_t slen, size_t strlen) const;
    size_t find_str(const char* s, size_t pos, size_t len) const;
    size_t rfind_str(const char* s, size_t pos, size_t len) const;
    size_t find_first_of_str(const char* s, size_t pos, size_t len) const;
    size_t find_last_of_str(const char* s, size_t pos, size_t len) const;
    size_t find_first_not_of_str(const char* s, size_t pos, size_t len) const;
    size_t find_last_not_of_str(const char* s, size_t pos, size_t len) const;
    BString();
    BString(size_t size, capacity cap);
    BString(const BString& str, size_t pos = 0, size_t n = NPOS);
    BString(const char* s, size_t rlen, size_t xlen);
    BString(const char* s, size_t n);
    BString(const char* s);
    BString(char c, size_t rep);
    ~BString();

    BString& operator=(const BString& str);
    BString& operator=(const char* s);
    BString& operator=(char c);
    BString& operator+=(const BString& rhs);
    BString& operator+=(const char* s);
    BString& operator+=(char c);

    BString& append(const BString& str, size_t pos = 0, size_t n = NPOS);
    BString& append(const char* s, size_t n);
    BString& append(const char* s);
    BString& append(char c, size_t rep = 1);
    BString& assign(const BString& str, size_t pos = 0, size_t n = NPOS);
    BString& assign(const char* s, size_t n);
    BString& assign(const char* s);
    BString& assign(char c, size_t rep = 1);
    BString& insert(size_t pos1, const BString& str, size_t pos2 = 0, size_t n = NPOS);
    BString& insert(size_t pos, const char* s, size_t n);
    BString& insert(size_t pos, const char* s);
    BString& insert(size_t pos, char c, size_t rep = 1);
    BString& erase(size_t pos = 0, size_t n = NPOS);
    BString& replace(size_t pos1, size_t n1, const BString& str, size_t pos2 = 0, size_t n2 = NPOS);
    BString& replace(size_t pos, size_t n1, const char* s, size_t n2);
    BString& replace(size_t pos, size_t n1, const char* s);
    BString& replace(size_t pos, size_t n, char c, size_t rep = 1);
    void put_at(size_t pos, char c);
    char& operator[](size_t pos);
    char* c_str() const;
    void resize(size_t n, char c);
    void resize(size_t n);
    void reserve(size_t n);
    size_t copy(char* s, size_t n, size_t pos = 0) const;
    size_t find(const BString& str, size_t pos = 0) const;
    size_t find(const char* s, size_t pos, size_t n) const;
    size_t find(const char* s, size_t pos = 0) const;
    size_t find(char c, size_t pos = 0) const;
    size_t rfind(const BString& str, size_t pos = NPOS) const;
    size_t rfind(const char* s, size_t pos, size_t n) const;
    size_t rfind(const char* s, size_t pos = NPOS) const;
    size_t rfind(char c, size_t pos = NPOS) const;
    size_t find_first_of(const BString& str, size_t pos = 0) const;
    size_t find_first_of(const char* s, size_t pos, size_t n) const;
    size_t find_first_of(const char* s, size_t pos = 0) const;
    size_t find_first_of(char c, size_t pos = 0) const;
    size_t find_last_of(const BString& str, size_t pos = NPOS) const;
    size_t find_last_of(const char* s, size_t pos, size_t n) const;
    size_t find_last_of(const char* s, size_t pos = NPOS) const;
    size_t find_last_of(char c, size_t pos = NPOS) const;
    size_t find_first_not_of(const BString& str, size_t pos = 0) const;
    size_t find_first_not_of(const char* s, size_t pos, size_t n) const;
    size_t find_first_not_of(const char* s, size_t pos = 0) const;
    size_t find_first_not_of(char c, size_t pos = 0) const;
    size_t find_last_not_of(const BString& str, size_t pos = NPOS) const;
    size_t find_last_not_of(const char* s, size_t pos, size_t n) const;
    size_t find_last_not_of(const char* s, size_t pos = NPOS) const;
    size_t find_last_not_of(char c, size_t pos = NPOS) const;
    BString substr(size_t pos = 0, size_t n = NPOS) const;
    int compare(const BString& str, size_t pos = 0, size_t n = NPOS) const;
    int compare(const char* s, size_t pos, size_t n) const;
    int compare(const char* s, size_t pos = 0) const;
    int compare(char c, size_t pos = 0, size_t rep = 1) const;

    bool operator==(const BString& str) const;
    bool operator!=(const BString& str) const;
    bool operator<(const BString& str) const;

    size_t length() const;
    size_t reserve() const;
    BString& assignDebug(const unsigned short* s);

    static basic_string_ref defaultReference;

private:
    basic_string_ref* reference;
};

class basic_string_ref
{
public:
    void delete_ptr();
    static void throwlength();
    static void throwrange();
    static char eos();
    basic_string_ref();
    basic_string_ref(size_t size, capacity cap);
    basic_string_ref(const BString& str, size_t pos, size_t rlen);
    basic_string_ref(const char* s, size_t rlen, size_t xlen);
    basic_string_ref(const char* s, size_t n);
    basic_string_ref(const char* s);
    basic_string_ref(char c, size_t rep);
    ~basic_string_ref();

    friend class BString;

private:
    char* ptr;
    size_t len;
    size_t res;
    size_t count;
};

struct string_char_baggage
{
    static char eos();
    static void assign(char& a, const char& b);
    static char* copy(char* dst, const char* src, size_t n);
    static size_t length(const char* s);
    static int compare(const char* s1, const char* s2, size_t n);
    static bool eq(const char& a, const char& b);
    static bool ne(const char& a, const char& b);
};

bool operator==(const char* lhs, const BString& rhs);
bool operator==(char lhs, const BString& rhs);
bool operator==(const BString& lhs, const char* rhs);
bool operator==(const BString& lhs, char rhs);
bool operator!=(const char* lhs, const BString& rhs);
bool operator!=(char lhs, const BString& rhs);
bool operator!=(const BString& lhs, const char* rhs);
bool operator!=(const BString& lhs, char rhs);
bool operator<(const char* lhs, const BString& rhs);
bool operator<(char lhs, const BString& rhs);
bool operator<(const BString& lhs, const char* rhs);
bool operator<(const BString& lhs, char rhs);
bool operator>(const char* lhs, const BString& rhs);
bool operator>(char lhs, const BString& rhs);
bool operator>(const BString& lhs, const char* rhs);
bool operator>(const BString& lhs, char rhs);
bool operator<=(const char* lhs, const BString& rhs);
bool operator<=(char lhs, const BString& rhs);
bool operator<=(const BString& lhs, const char* rhs);
bool operator<=(const BString& lhs, char rhs);
bool operator>=(const char* lhs, const BString& rhs);
bool operator>=(char lhs, const BString& rhs);
bool operator>=(const BString& lhs, const char* rhs);
bool operator>=(const BString& lhs, char rhs);

BString operator+(const BString& lhs, const BString& rhs);
BString operator+(const char* lhs, const BString& rhs);
BString operator+(char lhs, const BString& rhs);
BString operator+(const BString& lhs, const char* rhs);
BString operator+(const BString& lhs, char rhs);

#endif
