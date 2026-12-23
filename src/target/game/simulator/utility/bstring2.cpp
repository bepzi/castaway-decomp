#include "target/game/simulator/utility/bstring2.h"
#include "common/base/core/wcharutil.h"
#include <string.h>
#include <new>

template <class T>
class simple_allocator2
{
public:
    static T* allocate(size_t n)
    {
        if (n == 0)
        {
            return 0;
        }
        return (T*)MainHeap()->MallocWrapper(n * sizeof(T), 0);
    }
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

BString2 BString2::s_empty;
basic_string_ref2 BString2::defaultReference;

inline void string_wchar_baggage::assign(unsigned short& a, const unsigned short& b) { a = b; }

inline bool string_wchar_baggage::ne(const unsigned short& a, const unsigned short& b) { return a != b; }

inline unsigned short string_wchar_baggage::eos() { return 0; }

inline int string_wchar_baggage::compare(const unsigned short* a, const unsigned short* b, size_t n)
{ return memcmp(a, b, n * sizeof(unsigned short)); }

inline size_t string_wchar_baggage::length(const unsigned short* s)
{
    if (s)
    {
        return ewcslen(s);
    }
    return 0;
}

inline unsigned short* string_wchar_baggage::copy(unsigned short* dst, const unsigned short* src, size_t n)
{ return (unsigned short*)memmove(dst, src, n * sizeof(*dst)); }

void basic_string_ref2::delete_ptr()
{
    if (res)
    {
        simple_allocator2<unsigned short>::deallocate(ptr, res);
        res = 0;
        ptr = NULL;
    }
}

void basic_string_ref2::throwlength() {}

void basic_string_ref2::throwrange() {}

void BString2::delete_ref()
{
    reference->count--;
    if (reference->count == 0)
    {
        reference->~basic_string_ref2();
        simple_allocator2<basic_string_ref2>::deallocate(reference);
    }
}

size_t BString2::ref_count() const { return reference->count; }

unsigned short* BString2::point() { return reference->ptr; }

size_t& BString2::len() { return reference->len; }

inline unsigned short* BString2::data() const { return length() ? reference->ptr : NULL; }

unsigned short BString2::get_at(size_t pos) const
{
    if (pos >= length())
        basic_string_ref2::throwrange();
    return *(data() + pos);
}

unsigned short BString2::operator[](size_t pos) const
{
    if (pos < length())
        return *(data() + pos);
    return 0;
}

unsigned short basic_string_ref2::eos() { return string_wchar_baggage::eos(); }

basic_string_ref2::basic_string_ref2() { count++; }

unsigned short* basic_string_ref2::allocate(size_t n)
{
    unsigned short* p = simple_allocator2<unsigned short>::allocate(n + 1);
    string_wchar_baggage::assign(p[n], eos());
    return p;
}

basic_string_ref2::basic_string_ref2(const BString2& str, size_t pos, size_t rlen)
{
    len = rlen;
    res = rlen;
    if (rlen)
    {
        res = rlen + 1;
        ptr = simple_allocator2<unsigned short>::allocate(res);
        string_wchar_baggage::copy(ptr, str.data() + pos, len);
        string_wchar_baggage::assign(ptr[len], eos());
    }
    else
    {
        ptr = NULL;
    }
    count = 1;
}

basic_string_ref2::basic_string_ref2(const unsigned short* s, size_t rlen, size_t xlen)
{
    res = xlen;
    len = rlen;
    if (xlen)
    {
        res = xlen + 1;
        ptr = simple_allocator2<unsigned short>::allocate(res);
        if (len)
        {
            string_wchar_baggage::copy(ptr, s, len);
            string_wchar_baggage::assign(ptr[len], eos());
        }
    }
    else
    {
        ptr = NULL;
    }
    count = 1;
}

basic_string_ref2::basic_string_ref2(const unsigned short* s, size_t n)
{
    if (n == -1)
        throwlength();

    len = n;
    res = n;
    if (n)
    {
        res = n + 1;
        ptr = simple_allocator2<unsigned short>::allocate(res);
        string_wchar_baggage::copy(ptr, s, len);
        string_wchar_baggage::assign(ptr[len], eos());
    }
    else
    {
        ptr = NULL;
    }
    count = 1;
}

basic_string_ref2::basic_string_ref2(const unsigned short* s)
{
    if (s)
    {
        res = len = string_wchar_baggage::length(s);
    }
    else
    {
        res = len = 0;
    }

    if (res)
    {
        res += 1;
        ptr = simple_allocator2<unsigned short>::allocate(res);
        string_wchar_baggage::copy(ptr, s, len);
        string_wchar_baggage::assign(ptr[len], eos());
    }
    else
    {
        ptr = NULL;
    }
    count = 1;
}

basic_string_ref2::~basic_string_ref2() { delete_ptr(); }

unsigned short BString2::eos() { return string_wchar_baggage::eos(); }

void BString2::assign_str(const unsigned short* s, size_t slen)
{
    if (slen == -1)
        basic_string_ref2::throwlength();

    if (ref_count() > 1 || (slen && reserve() < slen + 1))
    {
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        basic_string_ref2* tmp = new (ptr) basic_string_ref2(s, slen);
        delete_ref();
        reference = tmp;
    }
    else
    {
        if (slen)
            string_wchar_baggage::copy(point(), s, slen);
        if (point())
            string_wchar_baggage::assign(*(point() + slen), eos());
    }
    reference->len = slen;
}

void BString2::append_str(const unsigned short* s, size_t slen)
{
    if (length() >= -1 - slen)
        basic_string_ref2::throwlength();

    if (ref_count() > 1 || slen + 1 > reserve() - length())
    {
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        basic_string_ref2* tmp = new (ptr) basic_string_ref2(data(), length(), length() + slen);
        delete_ref();
        reference = tmp;
    }

    if (slen)
    {
        string_wchar_baggage::copy(point() + length(), s, slen);
        string_wchar_baggage::assign(*(point() + length() + slen), eos());
    }
    reference->len += slen;
}

void BString2::replace_str(size_t xlen, size_t pos, const unsigned short* s, size_t slen)
{
    if (pos > length())
        basic_string_ref2::throwrange();
    if (length() - xlen >= -1 - slen)
        basic_string_ref2::throwlength();

    if (ref_count() > 1 || reserve() < (slen + length() + 1) - xlen)
    {
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        basic_string_ref2* tmp = new (ptr) basic_string_ref2(data(), pos, length() + slen - xlen);
        string_wchar_baggage::copy(tmp->ptr + pos + slen, data() + pos + xlen, length() - pos - xlen);
        string_wchar_baggage::assign(*(tmp->ptr + length() + slen - xlen), eos());
        tmp->len = length();
        delete_ref();
        reference = tmp;
    }
    else
    {
        if (slen < xlen)
        {
            string_wchar_baggage::copy(point() + pos + slen, data() + pos + xlen, length() - pos - xlen);
        }
        else
        {
            for (size_t count = length() - pos - xlen; count > 0; --count)
            {
                string_wchar_baggage::assign(*(point() + pos + slen + count - 1), *(data() + pos + xlen + count - 1));
            }
        }
        string_wchar_baggage::assign(*(point() + length() + slen - xlen), eos());
    }

    if (slen)
        string_wchar_baggage::copy(point() + pos, s, slen);
    reference->len += slen - xlen;
}

int BString2::compare_str(size_t pos, const unsigned short* str, size_t slen, size_t strlen) const
{
    if (pos > length())
        basic_string_ref2::throwrange();
    size_t rlen = (slen > strlen) ? strlen : slen;
    if (length() == 0)
        return str ? (eos() - *str) : eos();
    int result = string_wchar_baggage::compare(data() + pos, str, rlen);
    return result != 0 ? result : (length() - pos - strlen);
}

size_t BString2::find_str(const unsigned short* s, size_t pos, size_t len) const
{
    size_t count = pos;
    size_t place;
    if (length() == 0 || len == 0)
        return -1;

    while (len <= length() - count)
    {
        for (place = 0; place < len; ++place)
        {
            if (string_wchar_baggage::ne(*(s + len - 1 - place), *(data() + count + (len - 1 - place))))
                break;
        }
        if (place == len)
            return count;

        size_t shift = find(*(s + len - 1 - place), count + (len - place));
        if (shift == -1)
            return -1;
        count = shift - (len - place - 1);
    }
    return -1;
}

BString2::BString2()
{
    reference = &defaultReference;
    reference->count++;
}

BString2::BString2(const BString2& str, size_t pos, size_t n)
{
    if (pos > str.length())
        basic_string_ref2::throwrange();
    if (n > str.length() - pos)
        n = str.length() - pos;

    if (n == str.length() && str.ref_count() != -1)
    {
        (reference = str.reference)->count++;
    }
    else
    {
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        reference = new (ptr) basic_string_ref2(str, pos, n);
    }
}

BString2::BString2(const unsigned short* s, size_t rlen, size_t xlen)
{
    if (rlen >= -1 - xlen)
        basic_string_ref2::throwlength();
    void* ptr = simple_allocator2<basic_string_ref2>::allocate();
    reference = new (ptr) basic_string_ref2(s, rlen, rlen + xlen);
}

BString2::BString2(const unsigned short* s, size_t n)
{
    void* ptr = simple_allocator2<basic_string_ref2>::allocate();
    reference = new (ptr) basic_string_ref2(s, n);
}

BString2::BString2(const unsigned short* s)
{
    void* ptr = simple_allocator2<basic_string_ref2>::allocate();
    reference = new (ptr) basic_string_ref2(s);
}

BString2::~BString2()
{
    if (MainHeap()->IsInitialized())
    {
        delete_ref();
    }
}

BString2& BString2::operator=(const BString2& str)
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
            void* ptr = simple_allocator2<basic_string_ref2>::allocate();
            reference = new (ptr) basic_string_ref2(str, 0, str.length());
        }
    }
    return *this;
}

BString2& BString2::operator=(const unsigned short* s)
{
    assign_str(s, string_wchar_baggage::length(s));
    return *this;
}

BString2& BString2::operator+=(const BString2& rhs)
{
    append_str(rhs.data(), rhs.length());
    return *this;
}

BString2& BString2::operator+=(const unsigned short* s)
{
    append_str(s, string_wchar_baggage::length(s));
    return *this;
}

BString2& BString2::append(const BString2& str, size_t pos, size_t n)
{
    if (pos > str.length())
        basic_string_ref2::throwrange();
    if (n > str.length() - pos)
        n = str.length() - pos;
    append_str(str.data() + pos, n);
    return *this;
}

BString2& BString2::append(const unsigned short* s)
{
    append_str(s, string_wchar_baggage::length(s));
    return *this;
}

BString2& BString2::assign(const BString2& str, size_t pos, size_t n)
{
    if (pos > str.length())
        basic_string_ref2::throwrange();
    if (n > str.length() - pos)
        n = str.length() - pos;

    if (n == str.length() && str.ref_count() != -1)
    {
        delete_ref();
        (reference = str.reference)->count++;
    }
    else
    {
        assign_str(str.data() + pos, n);
    }
    return *this;
}

BString2& BString2::assign(const unsigned short* s)
{
    assign_str(s, string_wchar_baggage::length(s));
    return *this;
}

BString2& BString2::erase(size_t pos, size_t n)
{
    if (pos > length())
        basic_string_ref2::throwrange();
    if (n > length() - pos)
        n = length() - pos;

    if (ref_count() > 1)
    {
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        basic_string_ref2* tmp = new (ptr) basic_string_ref2(data(), pos, length());
        string_wchar_baggage::copy(tmp->ptr + pos, data() + pos + n, length() - n - pos);
        tmp->len = length() - n;
        delete_ref();
        reference = tmp;
    }
    else if (n == length())
    {
        reference->len = 0;
    }
    else if (n)
    {
        string_wchar_baggage::copy(point() + pos, data() + pos + n, length() - n - pos);
        reference->len -= n;
    }

    if (point())
        string_wchar_baggage::assign(*(point() + length()), eos());
    return *this;
}

BString2& BString2::replace(size_t pos1, size_t n1, const BString2& str, size_t pos2, size_t n2)
{
    if (pos2 > str.length())
        basic_string_ref2::throwrange();
    if (n1 > length() - pos1)
        n1 = length() - pos1;
    if (n2 > str.length() - pos2)
        n2 = str.length() - pos2;
    replace_str(n1, pos1, str.data() + pos2, n2);
    return *this;
}

BString2& BString2::replace(size_t pos, size_t n1, const unsigned short* s)
{
    if (n1 > length() - pos)
        n1 = length() - pos;
    replace_str(n1, pos, s, string_wchar_baggage::length(s));
    return *this;
}

BString2& BString2::replace(size_t pos, size_t n, unsigned short c, size_t rep)
{
    if (pos > length())
        basic_string_ref2::throwrange();
    size_t xlen = (n > length() - pos) ? (length() - pos) : n;
    if (length() - xlen >= -1 - rep)
        basic_string_ref2::throwlength();

    if (!rep)
        return erase(pos, n);

    size_t count;
    if (ref_count() > 1 || reserve() < length() - xlen + rep + 1)
    {
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        basic_string_ref2* tmp = new (ptr) basic_string_ref2(data(), pos, length() + ((xlen > rep) ? (xlen - rep) : 0));
        if (rep < xlen)
        {
            string_wchar_baggage::copy(tmp->ptr + pos + rep, data() + pos + xlen, length() - pos - xlen);
        }
        else
        {
            for (count = length() - xlen - pos; count > 0; --count)
            {
                string_wchar_baggage::assign(*(tmp->ptr + pos + rep + count - 1), *(data() + pos + xlen + count - 1));
            }
        }
        string_wchar_baggage::assign(*(tmp->ptr + rep + length() - xlen), eos());
        tmp->len = length();
        delete_ref();
        reference = tmp;
    }
    else
    {
        if (rep < xlen)
        {
            string_wchar_baggage::copy(point() + pos + rep, data() + pos + xlen, length() - pos - xlen);
        }
        else
        {
            for (count = length() - xlen - pos; count > 0; --count)
            {
                string_wchar_baggage::assign(*(point() + pos + rep + count - 1), *(data() + pos + xlen + count - 1));
            }
        }
        string_wchar_baggage::assign(*(point() + rep + length() - xlen), eos());
    }

    for (count = 0; count < rep; ++count)
    {
        string_wchar_baggage::assign(*(point() + pos + count), c);
    }

    reference->len += rep - xlen;
    return *this;
}

unsigned short& BString2::operator[](size_t pos)
{
    if (pos >= length())
        basic_string_ref2::throwrange();
    if (ref_count() > 1)
    {
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        basic_string_ref2* tmp = new (ptr) basic_string_ref2(data(), length(), length());
        delete_ref();
        reference = tmp;
    }
    return *(point() + pos);
}

unsigned short* BString2::c_str() const
{
    const unsigned short* result = data();
    return (unsigned short*)(result ? result : (const unsigned short*)L"");
}

size_t BString2::find(const BString2& str, size_t pos) const { return find_str(str.data(), pos, str.length()); }

size_t BString2::find(unsigned short c, size_t pos) const
{
    for (; pos < length() && string_wchar_baggage::ne(*(data() + pos), c); ++pos) {}
    return (pos < length()) ? pos : -1;
}

BString2 BString2::substr(size_t pos, size_t n) const
{
    if (pos > length())
        basic_string_ref2::throwrange();
    if (length())
    {
        if (n > length() - pos)
            n = length() - pos;
        return BString2(data() + pos, n);
    }
    return BString2();
}

int BString2::compare(const BString2& str, size_t pos, size_t n) const
{
    if (n > length() - pos)
        n = length() - pos;
    return compare_str(pos, str.data(), n, str.length());
}

int BString2::compare(const unsigned short* s, size_t pos) const
{ return compare_str(pos, s, length() - pos, string_wchar_baggage::length(s)); }

BString2 operator+(const BString2& lhs, unsigned short rhs)
{
    BString2 tmp(lhs.data(), lhs.length(), 1);
    string_wchar_baggage::assign(*(tmp.point() + lhs.length()), rhs);
    ++tmp.len();
    string_wchar_baggage::assign(*(tmp.point() + tmp.length()), tmp.eos());
    return BString2(tmp);
}

bool BString2::operator==(const BString2& str) const { return compare(str) == 0; }

bool BString2::operator!=(const BString2& str) const { return compare(str) != 0; }

size_t BString2::length() const { return reference->len; }

size_t BString2::reserve() const { return reference->res; }

BString2& BString2::assignDebug(const char* cstr)
{
    const char* str = cstr ? cstr : "";
    int len = strlen(str) + 1;
    unsigned short* s = new unsigned short[len];
    CopyCharStrToWString(str, s, len);
    assign(s);
    delete[] s;
    return *this;
}
