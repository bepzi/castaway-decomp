#include "target/game/simulator/utility/bstring.h"
#include "common/base/e_standard_heap.h"
#include <new>
#include <string.h>
#include "common/base/core/wcharutil.h"

template <class T>
class simple_allocator
{
public:
    static T* allocate(size_t n) { return n == 0 ? NULL : (T*)MainHeap()->MallocWrapper(n * sizeof(T), 0); }
    static T* allocate() { return (T*)MainHeap()->MallocWrapper(sizeof(T), 0); }
    static void deallocate(void* p, size_t n)
    {
        if (n)
        {
            MainHeap()->Free(p);
        }
    }
    static void deallocate(void* p) { MainHeap()->Free(p); }
};

basic_string_ref BString::defaultReference;

inline void string_char_baggage::assign(char& a, const char& b) { a = b; }

inline char string_char_baggage::eos() { return 0; }

inline int string_char_baggage::compare(const char* s1, const char* s2, size_t n) { return memcmp(s1, s2, n); }

inline size_t string_char_baggage::length(const char* s) { return s ? strlen(s) : 0; }

inline char* string_char_baggage::copy(char* dst, const char* src, size_t n) { return (char*)memmove(dst, src, n); }

void basic_string_ref::delete_ptr()
{
    if (res)
    {
        simple_allocator<char>::deallocate(ptr, res);
        res = 0;
        ptr = NULL;
    }
}

void basic_string_ref::throwlength() {}

void basic_string_ref::throwrange() {}

void BString::delete_ref()
{
    reference->count--;
    if (reference->count == 0)
    {
        reference->~basic_string_ref();
        simple_allocator<basic_string_ref>::deallocate(reference);
    }
}

size_t BString::ref_count() const { return reference->count; }

char* BString::data() const
{
    if (length())
    {
        return reference->ptr;
    }
    return NULL;
}

char* BString::point() { return reference->ptr; }

char basic_string_ref::eos() { return string_char_baggage::eos(); }

basic_string_ref::basic_string_ref() { count++; }

char* basic_string_ref::allocate(size_t n)
{
    char* p = simple_allocator<char>::allocate(n + 1);
    string_char_baggage::assign(p[n], eos());
    return p;
}

basic_string_ref::basic_string_ref(const BString& str, size_t pos, size_t rlen)
{
    len = rlen;
    res = rlen;
    if (rlen)
    {
        res = rlen + 1;
        ptr = simple_allocator<char>::allocate(res);
        string_char_baggage::copy(ptr, str.data() + pos, len);
        string_char_baggage::assign(ptr[len], eos());
    }
    else
    {
        ptr = NULL;
    }
    count = 1;
}

basic_string_ref::basic_string_ref(const char* s, size_t n)
{
    if (n == -1)
        throwlength();

    len = n;
    res = n;
    if (n)
    {
        res = n + 1;
        ptr = simple_allocator<char>::allocate(res);
        string_char_baggage::copy(ptr, s, len);
        string_char_baggage::assign(ptr[len], eos());
    }
    else
    {
        ptr = NULL;
    }
    count = 1;
}

basic_string_ref::basic_string_ref(const char* s)
{
    if (s)
    {
        res = len = string_char_baggage::length(s);
    }
    else
    {
        res = len = 0;
    }

    if (res)
    {
        res += 1;
        ptr = simple_allocator<char>::allocate(res);
        string_char_baggage::copy(ptr, s, len);
        string_char_baggage::assign(ptr[len], eos());
    }
    else
    {
        ptr = NULL;
    }
    count = 1;
}

basic_string_ref::~basic_string_ref() { delete_ptr(); }

char BString::eos() { return string_char_baggage::eos(); }

void BString::assign_str(const char* s, size_t slen)
{
    if (slen == -1)
        basic_string_ref::throwlength();

    if (ref_count() > 1 || (slen && reserve() < slen + 1))
    {
        void* ptr = simple_allocator<basic_string_ref>::allocate();
        basic_string_ref* tmp = new (ptr) basic_string_ref(s, slen);
        delete_ref();
        reference = tmp;
    }
    else
    {
        if (slen)
            string_char_baggage::copy(point(), s, slen);
        if (point())
            string_char_baggage::assign(*(point() + slen), eos());
    }
    reference->len = slen;
}

int BString::compare_str(size_t pos, const char* str, size_t slen, size_t strlen) const
{
    if (pos > length())
        basic_string_ref::throwrange();

    size_t rlen = (slen > strlen) ? strlen : slen;
    if (length() == 0)
    {
        if (str)
        {
            return eos() - *str;
        }
        return eos();
    }

    int result = string_char_baggage::compare(data() + pos, str, rlen);
    if (result != 0)
    {
        return result;
    }

    return length() - pos - strlen;
}

BString::BString() { (reference = &defaultReference)->count++; }

BString::BString(const char* s)
{
    void* ptr = simple_allocator<basic_string_ref>::allocate();
    reference = new (ptr) basic_string_ref(s);
}

BString::~BString() { delete_ref(); }

BString& BString::operator=(const BString& str)
{
    if (this != &str)
    {
        delete_ref();
        if (str.ref_count() != -1)
        {
            (reference = str.reference)->count++;
        }
        else
        {
            void* ptr = simple_allocator<basic_string_ref>::allocate();
            reference = new (ptr) basic_string_ref(str, 0, str.length());
        }
    }
    return *this;
}

BString& BString::operator=(const char* s)
{
    assign_str(s, string_char_baggage::length(s));
    return *this;
}

BString& BString::assign(const char* s)
{
    assign_str(s, string_char_baggage::length(s));
    return *this;
}

char* BString::c_str() const
{
    const char* result = data();
    return result ? (char*)result : (char*)"";
}

int BString::compare(const BString& str, size_t pos, size_t n) const
{
    size_t slen = (n > length() - pos) ? (length() - pos) : n;
    return compare_str(pos, str.data(), slen, str.length());
}

bool BString::operator==(const BString& str) const { return compare(str) == 0; }

size_t BString::length() const { return reference->len; }

size_t BString::reserve() const { return reference->res; }

BString& BString::assignDebug(const unsigned short* str)
{
    str = str ? str : (const unsigned short*)L"\0";
    int len = ewcslen(str) + 1;
    char* s = new char[len];
    CopyWStringToCharStr(str, s, len);
    assign(s);
    delete[] s;
    return *this;
}

bool BString::IsHeapInitialized() { return MainHeap()->IsInitialized(); }
