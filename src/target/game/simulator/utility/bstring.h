#ifndef TARGET_GAME_SIMULATOR_UTILITY_BSTRING_H
#define TARGET_GAME_SIMULATOR_UTILITY_BSTRING_H

#include "common/base/e_standard_heap.h"
#include <stddef.h>

class BString;
class basic_string_ref;

class BString
{
public:
    static bool IsHeapInitialized();
    void delete_ref();
    size_t ref_count() const;
    char* data() const;
    char* point();
    static char eos();
    void assign_str(const char* s, size_t slen);
    int compare_str(size_t pos, const char* str, size_t slen, size_t strlen) const;
    BString();
    BString(const BString& str, size_t pos = 0, size_t n = -1);
    BString(const char* s);
    ~BString();

    BString& operator=(const BString& str);
    BString& operator=(const char* s);

    BString& assign(const char* s);
    char* c_str() const;
    int compare(const BString& str, size_t pos = 0, size_t n = -1) const;

    bool operator==(const BString& str) const;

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
    static char* allocate(size_t n);
    void delete_ptr();
    static void throwlength();
    static void throwrange();
    static char eos();
    basic_string_ref();
    basic_string_ref(const BString& str, size_t pos, size_t rlen);
    basic_string_ref(const char* s, size_t n);
    basic_string_ref(const char* s);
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
};

#endif
