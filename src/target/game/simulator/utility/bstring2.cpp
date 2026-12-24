#include "target/game/simulator/utility/bstring2.h"
#include "common/base/core/wcharutil.h"
#include <string.h>
#include <new>

template <class T>
class simple_allocator2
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

BString2 BString2::s_empty;
basic_string_ref2 BString2::defaultReference;

inline void string_wchar_baggage::assign(unsigned short& a, const unsigned short& b) { a = b; }

inline bool string_wchar_baggage::eq(const unsigned short& a, const unsigned short& b) { return a == b; }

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

bool operator==(const unsigned short* lhs, const BString2& rhs) { return rhs.compare(lhs) == 0; }

bool operator==(unsigned short lhs, const BString2& rhs) { return rhs.compare(lhs) == 0; }

bool operator==(const BString2& lhs, const unsigned short* rhs) { return lhs.compare(rhs) == 0; }

bool operator==(const BString2& lhs, unsigned short rhs) { return lhs.compare(rhs) == 0; }

bool operator!=(const unsigned short* lhs, const BString2& rhs) { return rhs.compare(lhs) != 0; }

bool operator!=(unsigned short lhs, const BString2& rhs) { return rhs.compare(lhs) != 0; }

bool operator!=(const BString2& lhs, const unsigned short* rhs) { return lhs.compare(rhs) != 0; }

bool operator!=(const BString2& lhs, unsigned short rhs) { return lhs.compare(rhs) != 0; }

bool operator<(const unsigned short* lhs, const BString2& rhs) { return rhs.compare(lhs) > 0; }

bool operator<(unsigned short lhs, const BString2& rhs) { return rhs.compare(lhs) > 0; }

bool operator<(const BString2& lhs, const unsigned short* rhs) { return lhs.compare(rhs) < 0; }

bool operator<(const BString2& lhs, unsigned short rhs) { return lhs.compare(rhs) < 0; }

bool operator>(const unsigned short* lhs, const BString2& rhs) { return rhs.compare(lhs) < 0; }

bool operator>(unsigned short lhs, const BString2& rhs) { return rhs.compare(lhs) < 0; }

bool operator>(const BString2& lhs, const unsigned short* rhs) { return lhs.compare(rhs) > 0; }

bool operator>(const BString2& lhs, unsigned short rhs) { return lhs.compare(rhs) > 0; }

bool operator<=(const unsigned short* lhs, const BString2& rhs) { return rhs.compare(lhs) >= 0; }

bool operator<=(unsigned short lhs, const BString2& rhs) { return rhs.compare(lhs) >= 0; }

bool operator<=(const BString2& lhs, const unsigned short* rhs) { return lhs.compare(rhs) <= 0; }

bool operator<=(const BString2& lhs, unsigned short rhs) { return lhs.compare(rhs) <= 0; }

bool operator>=(const unsigned short* lhs, const BString2& rhs) { return rhs.compare(lhs) <= 0; }

bool operator>=(unsigned short lhs, const BString2& rhs) { return rhs.compare(lhs) <= 0; }

bool operator>=(const BString2& lhs, const unsigned short* rhs) { return lhs.compare(rhs) >= 0; }

bool operator>=(const BString2& lhs, unsigned short rhs) { return lhs.compare(rhs) >= 0; }

unsigned short basic_string_ref2::eos() { return string_wchar_baggage::eos(); }

basic_string_ref2::basic_string_ref2() { count++; }

basic_string_ref2::basic_string_ref2(size_t size, capacity cap)
{
    if (size == NPOS)
        throwlength();

    if (cap == default_size)
    {
        len = size;
        res = size;
        if (size)
        {
            res = size + 1;
            ptr = simple_allocator2<unsigned short>::allocate(res);
            for (size_t count = 0; count < len; ++count)
            {
                string_wchar_baggage::assign(ptr[count], eos());
            }
            string_wchar_baggage::assign(ptr[len], eos());
        }
        else
        {
            ptr = NULL;
        }
    }
    else
    {
        len = 0;
        res = size + 1;
        ptr = simple_allocator2<unsigned short>::allocate(res);
        string_wchar_baggage::assign(ptr[0], eos());
    }
    count = 1;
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
    if (n == NPOS)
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

basic_string_ref2::basic_string_ref2(unsigned short c, size_t rep)
{
    if (rep == NPOS)
        throwlength();

    len = rep;
    res = rep;
    if (rep)
    {
        res = rep + 1;
        ptr = simple_allocator2<unsigned short>::allocate(res);
        for (size_t count = 0; count < len; ++count)
        {
            string_wchar_baggage::assign(ptr[count], c);
        }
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
    if (slen == NPOS)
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
    if (length() >= NPOS - slen)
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

void BString2::insert_str(size_t pos, const unsigned short* s, size_t slen)
{
    if (pos > length())
        basic_string_ref2::throwrange();
    if (length() >= NPOS - slen)
        basic_string_ref2::throwlength();

    if (ref_count() > 1 || slen + 1 > reserve() - length())
    {
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        basic_string_ref2* tmp = new (ptr) basic_string_ref2(data(), pos, length() + slen);
        string_wchar_baggage::copy(tmp->ptr + pos + slen, data() + pos, length() - pos);
        string_wchar_baggage::assign(*(tmp->ptr + length() + slen), eos());
        tmp->len = length();
        delete_ref();
        reference = tmp;
    }
    else
    {
        for (size_t count = length() - pos; count > 0; --count)
        {
            string_wchar_baggage::assign(*(point() + pos + slen + count - 1), *(data() + pos + count - 1));
        }
        string_wchar_baggage::assign(*(point() + length() + slen), eos());
    }

    if (slen)
        string_wchar_baggage::copy(point() + pos, s, slen);
    reference->len += slen;
}

void BString2::replace_str(size_t xlen, size_t pos, const unsigned short* s, size_t slen)
{
    if (pos > length())
        basic_string_ref2::throwrange();
    if (length() - xlen >= NPOS - slen)
        basic_string_ref2::throwlength();

    if (ref_count() > 1 || reserve() < (length() + slen + 1) - xlen)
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
        return NPOS;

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
        if (shift == NPOS)
            return NPOS;
        count = shift - (len - place - 1);
    }
    return NPOS;
}

size_t BString2::rfind_str(const unsigned short* s, size_t pos, size_t len) const
{
    size_t count = (pos < length() - len) ? (pos + len) : length();
    size_t place;
    if (length() < len || len == 0)
        return NPOS;

    while (len <= count)
    {
        for (place = len; place > 0; --place)
        {
            if (string_wchar_baggage::ne(*(s + place - 1), *(data() + count - len + place - 1)))
                break;
        }
        if (place == 0)
            return count - len;

        count = rfind(*(s + place - 1), count - len + place - 1);
        if (count == NPOS)
            return NPOS;
        count += len - place + 1;
    }
    return NPOS;
}

size_t BString2::find_first_of_str(const unsigned short* s, size_t pos, size_t len) const
{
    size_t count = pos;
    size_t place;
    while (count < length())
    {
        for (place = 0; place < len && string_wchar_baggage::ne(*(data() + count), *(s + place)); ++place) {}
        if (place < len)
            break;
        ++count;
    }
    return (count < length()) ? count : NPOS;
}

size_t BString2::find_last_of_str(const unsigned short* s, size_t pos, size_t len) const
{
    size_t count = length();
    size_t place;
    if (pos < count)
        count = pos + 1;

    while (count-- > 0)
    {
        for (place = 0; place < len; ++place)
        {
            if (string_wchar_baggage::eq(*(data() + count), *(s + place)))
                return count;
        }
    }
    return NPOS;
}

size_t BString2::find_first_not_of_str(const unsigned short* s, size_t pos, size_t len) const
{
    size_t count = pos;
    size_t place;
    while (count < length())
    {
        for (place = 0; place < len && string_wchar_baggage::ne(*(data() + count), *(s + place)); ++place) {}
        if (place == len)
            break;
        ++count;
    }
    return (count < length()) ? count : NPOS;
}

size_t BString2::find_last_not_of_str(const unsigned short* s, size_t pos, size_t len) const
{
    size_t count = length();
    size_t place;
    if (pos < count)
        count = pos + 1;

    while (count-- > 0)
    {
        for (place = 0; place < len; ++place)
        {
            if (string_wchar_baggage::eq(*(data() + count), *(s + place)))
                break;
        }
        if (place == len)
            return count;
    }
    return NPOS;
}

BString2::BString2()
{
    reference = &defaultReference;
    reference->count++;
}

BString2::BString2(size_t size, capacity cap)
{
    void* ptr = simple_allocator2<basic_string_ref2>::allocate();
    reference = new (ptr) basic_string_ref2(size, cap);
}

BString2::BString2(const BString2& str, size_t pos, size_t n)
{
    if (pos > str.length())
        basic_string_ref2::throwrange();
    if (n > str.length() - pos)
        n = str.length() - pos;

    if (n == str.length() && str.ref_count() != NPOS)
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
    if (rlen >= NPOS - xlen)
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

BString2::BString2(unsigned short c, size_t rep)
{
    void* ptr = simple_allocator2<basic_string_ref2>::allocate();
    reference = new (ptr) basic_string_ref2(c, rep);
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
        if (str.ref_count() != NPOS)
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

BString2& BString2::operator=(unsigned short c)
{
    if (ref_count() == 1 && reserve() > 1)
    {
        string_wchar_baggage::assign(*point(), c);
        string_wchar_baggage::assign(*(point() + 1), eos());
        reference->len = 1;
    }
    else
    {
        delete_ref();
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        reference = new (ptr) basic_string_ref2(c, 1);
    }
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

BString2& BString2::operator+=(unsigned short c)
{
    if (length() >= NPOS - 1)
        basic_string_ref2::throwlength();

    if (ref_count() > 1 || reserve() < length() + 2)
    {
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        basic_string_ref2* tmp = new (ptr) basic_string_ref2(data(), length(), length() + 1);
        delete_ref();
        reference = tmp;
    }
    string_wchar_baggage::assign(*(point() + length()), c);
    ++reference->len;
    string_wchar_baggage::assign(*(point() + length()), eos());
    return *this;
}

BString2& BString2::append(const BString2& str, size_t pos, size_t n)
{
    if (pos > str.length())
        basic_string_ref2::throwrange();
    append_str(str.data() + pos, (n > str.length() - pos) ? (str.length() - pos) : n);
    return *this;
}

BString2& BString2::append(const unsigned short* s, size_t n)
{
    append_str(s, n);
    return *this;
}

BString2& BString2::append(const unsigned short* s)
{
    append_str(s, string_wchar_baggage::length(s));
    return *this;
}

BString2& BString2::append(unsigned short c, size_t rep)
{
    if (length() >= NPOS - rep)
        basic_string_ref2::throwlength();

    if (rep)
    {
        if (ref_count() > 1 || rep + 1 > reserve() - length())
        {
            void* ptr = simple_allocator2<basic_string_ref2>::allocate();
            basic_string_ref2* tmp = new (ptr) basic_string_ref2(data(), length(), length() + rep);
            delete_ref();
            reference = tmp;
        }

        for (size_t count = 0; count < rep; ++count)
        {
            string_wchar_baggage::assign(*(point() + length() + count), c);
        }
        string_wchar_baggage::assign(*(point() + length() + rep), eos());
        reference->len += rep;
    }
    return *this;
}

BString2& BString2::assign(const BString2& str, size_t pos, size_t n)
{
    if (pos > str.length())
        basic_string_ref2::throwrange();
    if (n > str.length() - pos)
        n = str.length() - pos;

    if (n == str.length() && str.ref_count() != NPOS)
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

BString2& BString2::assign(const unsigned short* s, size_t n)
{
    assign_str(s, n);
    return *this;
}

BString2& BString2::assign(const unsigned short* s)
{
    assign_str(s, string_wchar_baggage::length(s));
    return *this;
}

BString2& BString2::assign(unsigned short c, size_t rep)
{
    if (rep == NPOS)
        basic_string_ref2::throwlength();

    if (ref_count() > 1 || (rep && reserve() < rep + 1))
    {
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        basic_string_ref2* tmp = new (ptr) basic_string_ref2(c, rep);
        delete_ref();
        reference = tmp;
    }
    else
    {
        unsigned short* p = point();
        for (size_t count = 0; count < rep; ++count)
        {
            string_wchar_baggage::assign(*p++, c);
        }
        if (point())
            string_wchar_baggage::assign(*(point() + rep), eos());
        reference->len = rep;
    }
    return *this;
}

BString2& BString2::insert(size_t pos1, const BString2& str, size_t pos2, size_t n)
{
    if (pos2 > str.length())
        basic_string_ref2::throwrange();
    size_t slen = (n > str.length() - pos2) ? (str.length() - pos2) : n;
    insert_str(pos1, str.data() + pos2, slen);
    return *this;
}

BString2& BString2::insert(size_t pos, const unsigned short* s, size_t n)
{
    insert_str(pos, s, n);
    return *this;
}

BString2& BString2::insert(size_t pos, const unsigned short* s)
{
    insert_str(pos, s, string_wchar_baggage::length(s));
    return *this;
}

BString2& BString2::insert(size_t pos, unsigned short c, size_t rep)
{
    if (pos > length())
        basic_string_ref2::throwrange();
    if (length() >= NPOS - rep)
        basic_string_ref2::throwlength();

    if (rep)
    {
        size_t count;
        if (ref_count() > 1 || rep + 1 > reserve() - length())
        {
            void* ptr = simple_allocator2<basic_string_ref2>::allocate();
            basic_string_ref2* tmp = new (ptr) basic_string_ref2(data(), pos, length() + rep);
            string_wchar_baggage::copy(tmp->ptr + pos + rep, data() + pos, length() - pos);
            string_wchar_baggage::assign(*(tmp->ptr + length() + rep), eos());
            tmp->len = length();
            delete_ref();
            reference = tmp;
        }
        else
        {
            for (count = length() - pos; count > 0; --count)
            {
                string_wchar_baggage::assign(*(point() + pos + rep + count - 1), *(data() + pos + count - 1));
            }
            string_wchar_baggage::assign(*(point() + length() + rep), eos());
        }

        for (count = 0; count < rep; ++count)
        {
            string_wchar_baggage::assign(*(point() + pos + count), c);
        }
        reference->len += rep;
    }
    return *this;
}

BString2& BString2::erase(size_t pos, size_t n)
{
    if (pos > length())
        basic_string_ref2::throwrange();

    size_t xlen = (n > length() - pos) ? (length() - pos) : n;

    if (ref_count() > 1)
    {
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        basic_string_ref2* tmp = new (ptr) basic_string_ref2(data(), pos, length());
        string_wchar_baggage::copy(tmp->ptr + pos, data() + pos + xlen, length() - xlen - pos);
        tmp->len = length() - xlen;
        delete_ref();
        reference = tmp;
    }
    else if (xlen == length())
    {
        reference->len = 0;
    }
    else if (xlen)
    {
        string_wchar_baggage::copy(point() + pos, data() + pos + xlen, length() - xlen - pos);
        reference->len -= xlen;
    }

    if (point())
        string_wchar_baggage::assign(*(point() + length()), eos());
    return *this;
}

BString2& BString2::replace(size_t pos1, size_t n1, const BString2& str, size_t pos2, size_t n2)
{
    if (pos2 > str.length())
        basic_string_ref2::throwrange();
    size_t xlen = (n1 > length() - pos1) ? (length() - pos1) : n1;
    size_t slen = (n2 > str.length() - pos2) ? (str.length() - pos2) : n2;
    replace_str(xlen, pos1, str.data() + pos2, slen);
    return *this;
}

BString2& BString2::replace(size_t pos, size_t n1, const unsigned short* s, size_t n2)
{
    size_t xlen = (n1 > length() - pos) ? (length() - pos) : n1;
    replace_str(xlen, pos, s, n2);
    return *this;
}

BString2& BString2::replace(size_t pos, size_t n1, const unsigned short* s)
{
    size_t xlen = (n1 > length() - pos) ? (length() - pos) : n1;
    replace_str(xlen, pos, s, string_wchar_baggage::length(s));
    return *this;
}

BString2& BString2::replace(size_t pos, size_t n, unsigned short c, size_t rep)
{
    if (pos > length())
        basic_string_ref2::throwrange();
    size_t xlen = (n > length() - pos) ? (length() - pos) : n;
    if (length() - xlen >= NPOS - rep)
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

void BString2::put_at(size_t pos, unsigned short c)
{
    if (pos > length())
        basic_string_ref2::throwrange();

    if (ref_count() > 1 || (pos == length() && reserve() < length() + 2))
    {
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        basic_string_ref2* tmp = new (ptr) basic_string_ref2(data(), length(), length() + (pos == length()));
        delete_ref();
        reference = tmp;
    }

    if (pos == length())
    {
        string_wchar_baggage::assign(*(point() + length() + 1), eos());
        reference->len++;
    }
    string_wchar_baggage::assign(*(point() + pos), c);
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

void BString2::resize(size_t n, unsigned short c)
{
    if (n == NPOS)
        basic_string_ref2::throwlength();

    if (ref_count() > 1 || n + 1 > reserve())
    {
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        basic_string_ref2* tmp = new (ptr) basic_string_ref2(data(), (n > length()) ? length() : n, n);
        delete_ref();
        reference = tmp;
    }

    while (length() < n)
    {
        string_wchar_baggage::assign(*(point() + length()), c);
        reference->len++;
    }
    reference->len = n;
    if (point())
        string_wchar_baggage::assign(*(point() + n), eos());
}

void BString2::resize(size_t n) { resize(n, eos()); }

void BString2::reserve(size_t n)
{
    if (reserve() < n + 1)
    {
        void* ptr = simple_allocator2<basic_string_ref2>::allocate();
        basic_string_ref2* tmp = new (ptr) basic_string_ref2(data(), length(), n);
        delete_ref();
        reference = tmp;
    }
}

size_t BString2::copy(unsigned short* s, size_t n, size_t pos) const
{
    if (pos > length())
        basic_string_ref2::throwrange();
    size_t slen = (n > length() - pos) ? (length() - pos) : n;
    string_wchar_baggage::copy(s, data() + pos, slen);
    return slen;
}

size_t BString2::find(const BString2& str, size_t pos) const { return find_str(str.data(), pos, str.length()); }

size_t BString2::find(const unsigned short* s, size_t pos, size_t n) const { return find_str(s, pos, n); }

size_t BString2::find(const unsigned short* s, size_t pos) const
{ return find_str(s, pos, string_wchar_baggage::length(s)); }

size_t BString2::find(unsigned short c, size_t pos) const
{
    for (; pos < length() && string_wchar_baggage::ne(*(data() + pos), c); ++pos) {}
    return (pos < length()) ? pos : NPOS;
}

size_t BString2::rfind(const BString2& str, size_t pos) const { return rfind_str(str.data(), pos, str.length()); }

size_t BString2::rfind(const unsigned short* s, size_t pos, size_t n) const { return rfind_str(s, pos, n); }

size_t BString2::rfind(const unsigned short* s, size_t pos) const
{ return rfind_str(s, pos, string_wchar_baggage::length(s)); }

size_t BString2::rfind(unsigned short c, size_t pos) const
{
    size_t count = (pos < length()) ? (pos + 1) : length();
    for (; count > 0 && string_wchar_baggage::ne(*(data() + count - 1), c); --count) {}
    return count - 1;
}

size_t BString2::find_first_of(const BString2& str, size_t pos) const
{ return find_first_of_str(str.data(), pos, str.length()); }

size_t BString2::find_first_of(const unsigned short* s, size_t pos, size_t n) const
{ return find_first_of_str(s, pos, n); }

size_t BString2::find_first_of(const unsigned short* s, size_t pos) const
{ return find_first_of_str(s, pos, string_wchar_baggage::length(s)); }

size_t BString2::find_first_of(unsigned short c, size_t pos) const { return find(c, pos); }

size_t BString2::find_last_of(const BString2& str, size_t pos) const
{ return find_last_of_str(str.data(), pos, str.length()); }

size_t BString2::find_last_of(const unsigned short* s, size_t pos, size_t n) const
{ return find_last_of_str(s, pos, n); }

size_t BString2::find_last_of(const unsigned short* s, size_t pos) const
{ return find_last_of_str(s, pos, string_wchar_baggage::length(s)); }

size_t BString2::find_last_of(unsigned short c, size_t pos) const { return rfind(c, pos); }

size_t BString2::find_first_not_of(const BString2& str, size_t pos) const
{ return find_first_not_of_str(str.data(), pos, str.length()); }

size_t BString2::find_first_not_of(const unsigned short* s, size_t pos, size_t n) const
{ return find_first_not_of_str(s, pos, n); }

size_t BString2::find_first_not_of(const unsigned short* s, size_t pos) const
{ return find_first_not_of_str(s, pos, string_wchar_baggage::length(s)); }

size_t BString2::find_first_not_of(unsigned short c, size_t pos) const
{
    for (; pos < length() && !string_wchar_baggage::ne(*(data() + pos), c); ++pos) {}
    return (pos < length()) ? pos : NPOS;
}

size_t BString2::find_last_not_of(const BString2& str, size_t pos) const
{ return find_last_not_of_str(str.data(), pos, str.length()); }

size_t BString2::find_last_not_of(const unsigned short* s, size_t pos, size_t n) const
{ return find_last_not_of_str(s, pos, n); }

size_t BString2::find_last_not_of(const unsigned short* s, size_t pos) const
{ return find_last_not_of_str(s, pos, string_wchar_baggage::length(s)); }

size_t BString2::find_last_not_of(unsigned short c, size_t pos) const
{
    size_t count = (pos < length()) ? (pos + 1) : length();
    for (; count > 0 && !string_wchar_baggage::ne(*(data() + count - 1), c); --count) {}
    return (count > 0) ? (count - 1) : NPOS;
}

BString2 BString2::substr(size_t pos, size_t n) const
{
    if (pos > length())
        basic_string_ref2::throwrange();
    if (length())
    {
        return BString2(data() + pos, (n > length() - pos) ? (length() - pos) : n);
    }
    return BString2();
}

int BString2::compare(const BString2& str, size_t pos, size_t n) const
{
    size_t slen = (n > length() - pos) ? (length() - pos) : n;
    return compare_str(pos, str.data(), slen, str.length());
}

int BString2::compare(const unsigned short* s, size_t pos, size_t n) const
{ return compare_str(pos, s, length() - pos, n); }

int BString2::compare(const unsigned short* s, size_t pos) const
{ return compare_str(pos, s, length() - pos, string_wchar_baggage::length(s)); }

int BString2::compare(unsigned short c, size_t pos, size_t rep) const
{
    if (pos > length())
        basic_string_ref2::throwrange();

    size_t slen = length() - pos;
    size_t rlen = (slen > rep) ? rep : slen;
    for (size_t count = 0; count < rlen; ++count)
    {
        if (string_wchar_baggage::ne(*(data() + pos + count), c))
            return *(data() + pos + count) - c;
    }
    return slen - rep;
}

BString2 operator+(const BString2& lhs, const BString2& rhs)
{
    BString2 tmp(lhs.data(), lhs.length(), rhs.length());
    tmp.append(rhs);
    return BString2(tmp);
}

BString2 operator+(const unsigned short* lhs, const BString2& rhs)
{
    BString2 tmp(lhs, string_wchar_baggage::length(lhs), rhs.length());
    tmp += rhs;
    return BString2(tmp);
}

BString2 operator+(unsigned short lhs, const BString2& rhs)
{
    BString2 tmp(&lhs, 1, rhs.length());
    tmp.append(rhs);
    return BString2(tmp);
}

BString2 operator+(const BString2& lhs, const unsigned short* rhs)
{
    BString2 tmp(lhs.data(), lhs.length(), string_wchar_baggage::length(rhs));
    tmp.append(rhs);
    return BString2(tmp);
}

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

bool BString2::operator<(const BString2& str) const { return compare(str) < 0; }

size_t BString2::length() const { return reference->len; }

size_t BString2::reserve() const { return reference->res; }

BString2& BString2::assignDebug(const char* str)
{
    str = str ? str : "";
    int len = strlen(str) + 1;
    unsigned short* s = new unsigned short[len];
    CopyCharStrToWString(str, s, len);
    assign(s);
    delete[] s;
    return *this;
}
