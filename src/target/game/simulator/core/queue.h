#ifndef TARGET_GAME_SIMULATOR_CORE_QUEUE_H
#define TARGET_GAME_SIMULATOR_CORE_QUEUE_H

#include "common/base/core/e_debug.h"

template <class T, int N>
class Queue
{
public:
    Queue() { Clear(); }
    void Clear() { fFirst = fLast = 0; }
    bool Enqueue(const T& e)
    {
        if (fLast - fFirst < N)
        {
            fElems[fLast % N] = e;
            fLast++;
            return true;
        }
        return false;
    }
    bool Dequeue(T& e)
    {
        if (fLast > fFirst)
        {
            e = fElems[fFirst % N];
            fFirst++;
            return true;
        }
        return false;
    }
    unsigned int Count() const { return fLast - fFirst; }
    bool Peek(unsigned int i, T& elem) const
    {
        if (i >= fLast - fFirst)
        {
            return false;
        }
        elem = Peek(i);
        return true;
    }
    bool Insert(const T& elem, unsigned int depth);
    bool Remove(unsigned int i, unsigned int removeCount);
    void Remove(const T& e);
    bool Contains(const T& e) const;
    T& Peek(unsigned int i)
    {
        E_ASSERT(i < fLast - fFirst);
        return fElems[(fFirst + i) % N];
    }
    const T& Peek(unsigned int i) const
    {
        E_ASSERT(i < fLast - fFirst);
        return fElems[(fFirst + i) % N];
    }

protected:
    T fElems[N];
    unsigned int fFirst;
    unsigned int fLast;
};

template <class T, int N>
inline bool Queue<T, N>::Insert(const T& elem, unsigned int depth)
{
    if (fLast - fFirst < N)
    {
        unsigned int moveIndex = fLast;
        while (moveIndex > fFirst + depth)
        {
            fElems[moveIndex % N] = fElems[(moveIndex - 1) % N];
            moveIndex--;
        }
        fElems[moveIndex % N] = elem;
        fLast++;
        return true;
    }
    return false;
}

template <class T, int N>
inline bool Queue<T, N>::Remove(unsigned int i, unsigned int removeCount)
{
    if (i == 0)
    {
        fFirst += removeCount;
        return true;
    }

    if (fLast >= removeCount + (fFirst + i))
    {
        unsigned int moveIndex = fFirst + i;
        for (int cnt = fLast - fFirst - i - removeCount; cnt != 0; cnt--)
        {
            fElems[moveIndex % N] = fElems[(moveIndex + removeCount) % N];
            moveIndex++;
        }
        fLast -= removeCount;
        return true;
    }

    return false;
}

template <class T, int N>
inline bool Queue<T, N>::Contains(const T& e) const
{
    for (unsigned int cnt = fFirst; cnt < fLast; cnt++)
    {
        if (fElems[cnt % N] == e)
        {
            return true;
        }
    }
    return false;
}

template <class T, int N>
inline void Queue<T, N>::Remove(const T& e)
{
    bool found = false;
    for (unsigned int cnt = fFirst; cnt < fLast; cnt++)
    {
        if (fElems[cnt % N] == e)
        {
            found = true;
        }

        if (found && cnt < fLast - 1)
        {
            fElems[cnt % N] = fElems[(cnt + 1) % N];
        }
    }

    if (found)
    {
        fLast--;
    }
}

#endif
