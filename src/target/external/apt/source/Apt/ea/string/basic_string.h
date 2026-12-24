#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_EA_STRING_BASIC_STRING_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_EA_STRING_BASIC_STRING_H

#include "target/external/apt/source/Apt/ea/string/default_policy.h"

namespace EA
{
    namespace String
    {
        namespace Impl
        {
            template <int N>
            struct UseCapacity
            {
                UseCapacity(int n)
                {
                    mSize = n;
                    mCapacity = n;
                }
                void Capacity(int n) { mCapacity = n; }

                int Capacity() const { return mCapacity; }

            protected:
                int mSize;

            private:
                int mCapacity;
            };
        } // namespace Impl

        template <class Encoding, class Policy>
        class BasicString : public Impl::UseCapacity<Policy::kSmallStringSize>
        {
        public:
            typedef typename Encoding::value_type T;

            struct DbgIterator;

            template <class Elem, class Derived>
            class DbgIteratorBase
            {
            public:
                Derived& operator++()
                {
                    ++mPtr;
                    return (Derived&)*this;
                }
                Derived& operator--()
                {
                    --mPtr;
                    return (Derived&)*this;
                }
                Derived operator++(int)
                {
                    Derived tmp((Derived&)*this);
                    ++mPtr;
                    return tmp;
                }
                bool operator==(const Derived& other) const
                {
                    AssertSameRange(other);
                    return mPtr == other.mPtr;
                }
                bool operator!=(const Derived& other) const
                {
                    AssertSameRange(other);
                    return mPtr != other.mPtr;
                }
                Derived operator+(int n) const { return Derived(mPtr + n, mBegin, mEnd); }
                int operator-(const DbgIteratorBase& other) const
                {
                    AssertSameRange(other);
                    return mPtr - other.mPtr;
                }
                void Validate() const
                { Policy::Assert(mPtr >= mBegin && mPtr < mEnd, "Trying to dereference an invalid iterator"); }
                void AssertSameRange(const DbgIteratorBase& o) const
                { Policy::Assert(mBegin == o.mBegin && mEnd == o.mEnd, "Iterators are not in same range"); }

                DbgIteratorBase(Elem* cur, Elem* begin, Elem* end)
                {
                    mPtr = cur;
                    mBegin = begin;
                    mEnd = end;
                }

            protected:
                Elem* mPtr;
                Elem* mBegin;
                Elem* mEnd;
            };

            struct DbgIterator : public DbgIteratorBase<T, DbgIterator>
            {
            public:
                DbgIterator(T* cur, T* begin, T* end) : BasicString::DbgIteratorBase<T, DbgIterator>(cur, begin, end) {}
                T* operator->() const
                {
                    this->Validate();
                    return this->mPtr;
                }
                T& operator*() const
                {
                    this->Validate();
                    return *this->mPtr;
                }
            };

            struct DbgIteratorFactory
            {
                DbgIteratorFactory(T* begin, T* end)
                {
                    mBegin = begin;
                    mEnd = end;
                }
                DbgIterator Begin() { return DbgIterator(mBegin, mBegin, mEnd); }
                DbgIterator End() { return DbgIterator(mEnd, mBegin, mEnd); }

            private:
                T* mBegin;
                T* mEnd;
            };

            static T* ReAlloc(const T* p, int oldNum, int newNum) { return Policy::ReAlloc(p, oldNum, newNum); }
            static char* ReAllocRaw(const char* p, int oldNum, int newNum)
            { return Policy::ReAlloc(p, oldNum, newNum); }
            void operator delete(void* p) { ReAllocRaw((const char*)p, 0, 0); }

            BasicString() : Impl::UseCapacity<Policy::kSmallStringSize>(0), mString(mSmallString) {}

            ~BasicString()
            {
                if (!DoingSmallStringOptimization())
                {
                    ReAlloc(mString, 0, 0);
                }
            }

            int Size() const { return this->mSize; }
            void Swap(BasicString& other)
            {
                int size = other.mSize;
                other.mSize = this->mSize;
                this->mSize = size;

                int capa = other.Capacity();
                other.Capacity(this->Capacity());
                this->Capacity(capa);

                bool doingSmallString = DoingSmallStringOptimization();
                bool otherDoingSmallString = other.DoingSmallStringOptimization();
                T* otherString = other.mString;
                T* string = mString;

                if (otherDoingSmallString)
                {
                    mString = mSmallString;
                }
                else
                {
                    mString = otherString;
                }
                if (doingSmallString)
                {
                    other.mString = other.mSmallString;
                }
                else
                {
                    other.mString = string;
                }

                if (otherDoingSmallString || doingSmallString)
                {
                    T s[Policy::kSmallStringSize + 1];
                    s[Policy::kSmallStringSize] = T();
                    Policy::Copy(mSmallString, mSmallString + Policy::kSmallStringSize + 1, s);
                    Policy::Copy(other.mSmallString, other.mSmallString + Policy::kSmallStringSize + 1, mSmallString);
                    Policy::Copy(s, s + Policy::kSmallStringSize + 1, other.mSmallString);
                }
            }
            DbgIterator Begin() { return DbgIteratorFactory(mString, mString + this->mSize).Begin(); }
            DbgIterator End() { return DbgIteratorFactory(mString, mString + this->mSize).End(); }

            void Reserve(int capacity)
            {
                if (capacity <= this->Capacity())
                {
                    return;
                }

                if (capacity <= Policy::kSmallStringSize)
                {
                    this->Capacity(capacity);
                    return;
                }

                if (!Policy::kUseLargeString)
                {
                    Policy::Assert(false, "No large string violation");
                    return;
                }

                T* string = ReAlloc(0, 0, capacity + 1);
                Policy::Copy(Begin(), End(), string);

                this->Capacity(capacity);
                if (!DoingSmallStringOptimization())
                {
                    ReAlloc(mString, 0, 0);
                }
                mString = string;
                mString[this->mSize] = T();
            }

            void PushBack(const T& c) { Insert(&c, &c + 1, End()); }

            template <class InputIterator>
            void Insert(const InputIterator& begin, const InputIterator& end, const DbgIterator& at)
            {
                int distance = end - begin;
                Policy::Assert(!(distance < 0), "Can't pass negative ranges, c&b.");
                if (!distance)
                {
                    return;
                }

                int newSize = this->mSize + distance;
                if (newSize < this->Capacity())
                {
                    if (at == End())
                    {
                        T* pDest = mString + this->mSize;
                        Policy::Copy(begin, end, pDest);
                        mString[newSize] = T();
                    }
                    else
                    {
                        Policy::Move(at, End(), mString + (at - Begin()) + distance);
                        Policy::Copy(begin, end, at);
                        mString[newSize] = T();
                    }
                    this->mSize = newSize;
                    return;
                }

                int newCapacity = this->Capacity() * Policy::GrowthFactor();
                if (newCapacity < newSize)
                {
                    newCapacity = newSize;
                }

                int insertPos = at - Begin();
                Reserve(newCapacity);
                Insert(begin, end, Begin() + insertPos);
            }

            bool DoingSmallStringOptimization() const { return mString == mSmallString; }

        private:
            T* mString;
            T mSmallString[Policy::kSmallStringSize + 1];
        };
    } // namespace String
} // namespace EA

#endif
