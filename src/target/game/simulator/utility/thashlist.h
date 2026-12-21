#ifndef TARGET_GAME_SIMULATOR_UTILITY_THASHLIST_H
#define TARGET_GAME_SIMULATOR_UTILITY_THASHLIST_H

#include <string.h>

template <class T, class T2, int N>
struct HashList;

template <class T, class T2, int N>
struct HashIterator
{
    HashIterator() : i(0), node(0) {}
    operator T**() { return &node; }
    T** operator++()
    {
        if (node)
        {
            node = node->pNextHash;
            if (!node)
            {
                i++;
            }
        }
        if (!node)
        {
            while (i < N)
            {
                T* n = pList->table[i];
                if (n)
                {
                    node = n;
                    break;
                }
                i++;
            }
        }
        return &node;
    }

    bool operator==(const HashIterator& other) { return i == other.i && node == other.node && pList == other.pList; }
    bool operator!=(const HashIterator& other) { return !(*this == other); }

    HashList<T, T2, N>* pList;
    int i;
    T* node;
};

template <class T, class T2, int N>
struct HashList
{
    HashList() { memset(this, 0, sizeof(*this)); }
    ~HashList() { clear(); }
    void resetHash(int i)
    {
        T* node = table[i];
        if (node)
        {
            table[i] = 0;
            while (node)
            {
                T* tmp = node;
                node = node->pNextHash;
                tmp->destroy();
            }
        }
    }
    int getSize(int i) const
    {
        int result = 0;
        for (T* node = table[i]; node; node = node->pNextHash)
        {
            result++;
        }
        return result;
    }
    void clear()
    {
        for (int i = 0; i < N; i++)
        {
            resetHash(i);
        }
    }
    int size() const
    {
        int i;
        int result = 0;
        for (i = 0; i < N; i++)
            result += getSize(i);
        return result;
    }
    void addNode(T* node, unsigned int hash)
    {
        hash &= N - 1;
        node->pNextHash = table[hash];
        table[hash] = node;
    }
    void addNode(T* node)
    {
        unsigned int key = node->hash();
        addNode(node, key);
    }
    void removeNode(T* node)
    {
        unsigned int key = node->hash() & (N - 1);
        T* prev = table[key];
        if (node == prev)
        {
            table[key] = prev->pNextHash;
        }
        else if (prev)
        {
            while (prev->pNextHash && prev->pNextHash != node)
            {
                prev = prev->pNextHash;
            }
            if (prev->pNextHash)
            {
                prev->pNextHash = node->pNextHash;
            }
        }
    }

    T* findItem(const T2& cmp, unsigned int hash)
    {
        hash &= N - 1;
        T* node = table[hash];
        T* prev = 0;
        while (node)
        {
            if (node->compare(cmp))
            {
                if (prev)
                {
                    prev->pNextHash = node->pNextHash;
                    node->pNextHash = table[hash];
                    table[hash] = node;
                }
                break;
            }
            prev = node;
            node = node->pNextHash;
        }
        return node;
    }
    T* findItem(const T2& cmp) { return findItem(cmp, T::hash(cmp)); }
    HashIterator<T, T2, N> find(const T2& cmp, unsigned int key)
    {
        key &= N - 1;
        T* node = table[key];
        HashIterator<T, T2, N> result;
        result.pList = this;
        result.i = key;
        for (; node; node = node->pNextHash)
        {
            if (node->compare(cmp))
                break;
        }
        if (node)
        {
            result.node = node;
        }
        else
        {
            result.i = N;
        }
        return result;
    }
    HashIterator<T, T2, N> find(const T2& cmp) { return find(cmp, T::hash(cmp)); }

    HashIterator<T, T2, N> begin()
    {
        HashIterator<T, T2, N> result;
        result.pList = this;
        result.i = 0;
        while (result.i < N)
        {
            T* n = result.pList->table[result.i];
            if (n)
            {
                result.node = n;
                break;
            }
            result.i++;
        }
        return result;
    }

    HashIterator<T, T2, N> end()
    {
        HashIterator<T, T2, N> result;
        result.pList = this;
        result.i = N;
        return result;
    }

    T* table[N];
};

#endif
