#include "common/base/core/e_redblacktree.h"

ERedBlackTreeNode ERedBlackTree::m_sentinel = {
    &ERedBlackTree::m_sentinel, &ERedBlackTree::m_sentinel, 0, 0, 0, RB_BLACK, 0, 0,
};

ERedBlackTree::ERedBlackTree() : m_pRoot(&m_sentinel) {}

void ERedBlackTree::RotateLeft(ERedBlackTreeNode* x)
{
    ERedBlackTreeNode* y = x->pRight;
    x->pRight = y->pLeft;
    if (y->pLeft != &m_sentinel)
    {
        y->pLeft->pParent = x;
    }

    if (y != &m_sentinel)
    {
        y->pParent = x->pParent;
    }
    if (x->pParent)
    {
        if (x == x->pParent->pLeft)
        {
            x->pParent->pLeft = y;
        }
        else
        {
            x->pParent->pRight = y;
        }
    }
    else
    {
        m_pRoot = y;
    }

    y->pLeft = x;
    if (x != &m_sentinel)
    {
        x->pParent = y;
    }
}

void ERedBlackTree::RotateRight(ERedBlackTreeNode* x)
{
    ERedBlackTreeNode* y = x->pLeft;
    x->pLeft = y->pRight;
    if (y->pRight != &m_sentinel)
    {
        y->pRight->pParent = x;
    }

    if (y != &m_sentinel)
    {
        y->pParent = x->pParent;
    }
    if (x->pParent)
    {
        if (x == x->pParent->pRight)
        {
            x->pParent->pRight = y;
        }
        else
        {
            x->pParent->pLeft = y;
        }
    }
    else
    {
        m_pRoot = y;
    }

    y->pRight = x;
    if (x != &m_sentinel)
    {
        x->pParent = y;
    }
}

void ERedBlackTree::InsertFixup(ERedBlackTreeNode* x)
{
    while (x != m_pRoot && x->pParent->color == RB_RED)
    {
        if (x->pParent == x->pParent->pParent->pLeft)
        {
            ERedBlackTreeNode* y = x->pParent->pParent->pRight;
            if (y->color == RB_RED)
            {
                x->pParent->color = RB_BLACK;
                y->color = RB_BLACK;
                x->pParent->pParent->color = RB_RED;
                x = x->pParent->pParent;
                continue;
            }

            if (x == x->pParent->pRight)
            {
                x = x->pParent;
                RotateLeft(x);
            }
            x->pParent->color = RB_BLACK;
            x->pParent->pParent->color = RB_RED;
            RotateRight(x->pParent->pParent);
        }
        else
        {
            ERedBlackTreeNode* y = x->pParent->pParent->pLeft;
            if (y->color == RB_RED)
            {
                x->pParent->color = RB_BLACK;
                y->color = RB_BLACK;
                x->pParent->pParent->color = RB_RED;
                x = x->pParent->pParent;
                continue;
            }

            if (x == x->pParent->pLeft)
            {
                x = x->pParent;
                RotateRight(x);
            }
            x->pParent->color = RB_BLACK;
            x->pParent->pParent->color = RB_RED;
            RotateLeft(x->pParent->pParent);
        }
    }

    m_pRoot->color = RB_BLACK;
}

unsigned int& ERedBlackTree::operator[](unsigned int key)
{
    ERedBlackTreeNode* pParent = FindKeyOrParent(key);
    if (pParent && pParent->key == key)
    {
        return pParent->value;
    }
    RBIteratorPtrType* i = InsertAt(pParent, key, 0);
    return ((ERedBlackTreeNode*)i)->value;
}

ERedBlackTreeNode* ERedBlackTree::FindKeyOrParent(unsigned int key) const
{
    ERedBlackTreeNode* pCurrent = m_pRoot;
    ERedBlackTreeNode* pParent = NULL;
    while (pCurrent != &m_sentinel)
    {
        if (key == pCurrent->key)
        {
            return pCurrent;
        }

        pParent = pCurrent;
        pCurrent = key < pCurrent->key ? pCurrent->pLeft : pCurrent->pRight;
    }

    return pParent;
}

RBIteratorPtrType* ERedBlackTree::SetValue(unsigned int key, unsigned int value)
{
    ERedBlackTreeNode* p = FindKeyOrParent(key);
    if (p && p->key == key)
    {
        p->value = value;
        return (RBIteratorPtrType*)p;
    }
    return InsertAt(p, key, value);
}

inline ERedBlackTreeNode* FindParent(ERedBlackTreeNode* pRoot, unsigned int key)
{
    ERedBlackTreeNode* pCurrent = pRoot;
    ERedBlackTreeNode* pParent = NULL;
    while (pCurrent != &ERedBlackTree::m_sentinel)
    {
        pParent = pCurrent;
        pCurrent = key < pCurrent->key ? pCurrent->pLeft : pCurrent->pRight;
    }

    return pParent;
}

RBIteratorPtrType* ERedBlackTree::Insert(unsigned int key, unsigned int value, bool bAllowDuplicates)
{
    if (bAllowDuplicates)
    {
        return InsertAt(FindParent(m_pRoot, key), key, value);
    }

    ERedBlackTreeNode* p = FindKeyOrParent(key);
    if (p && p->key == key)
    {
        return NULL;
    }
    return InsertAt(p, key, value);
}

RBIteratorPtrType* ERedBlackTree::InsertAt(ERedBlackTreeNode* pParent, unsigned int key, unsigned int value)
{
    ERedBlackTreeNode* x = new ERedBlackTreeNode;
    if (!x)
    {
        return NULL;
    }

    x->pParent = pParent;
    x->pLeft = &m_sentinel;
    x->pRight = &m_sentinel;
    x->color = RB_RED;
    x->key = key;
    x->value = value;

    if (pParent)
    {
        if (key < pParent->key)
        {
            pParent->pLeft = x;
            m_list.InsertBefore(pParent, x);
        }
        else
        {
            pParent->pRight = x;
            m_list.InsertAfter(pParent, x);
        }
    }
    else
    {
        m_pRoot = x;
        m_list.AddHead(x);
    }

    InsertFixup(x);
    return (RBIteratorPtrType*)x;
}

void ERedBlackTree::RemoveFixup(ERedBlackTreeNode* x)
{
    while (x != m_pRoot && x->color == RB_BLACK)
    {
        if (x == x->pParent->pLeft)
        {
            ERedBlackTreeNode* w = x->pParent->pRight;
            if (w->color == RB_RED)
            {
                w->color = RB_BLACK;
                x->pParent->color = RB_RED;
                RotateLeft(x->pParent);
                w = x->pParent->pRight;
            }

            if (w->pLeft->color == RB_BLACK && w->pRight->color == RB_BLACK)
            {
                w->color = RB_RED;
                x = x->pParent;
                continue;
            }

            if (w->pRight->color == RB_BLACK)
            {
                w->pLeft->color = RB_BLACK;
                w->color = RB_RED;
                RotateRight(w);
                w = x->pParent->pRight;
            }
            w->color = x->pParent->color;
            x->pParent->color = RB_BLACK;
            w->pRight->color = RB_BLACK;
            RotateLeft(x->pParent);
            x = m_pRoot;
        }
        else
        {
            ERedBlackTreeNode* w = x->pParent->pLeft;
            if (w->color == RB_RED)
            {
                w->color = RB_BLACK;
                x->pParent->color = RB_RED;
                RotateRight(x->pParent);
                w = x->pParent->pLeft;
            }

            if (w->pRight->color == RB_BLACK && w->pLeft->color == RB_BLACK)
            {
                w->color = RB_RED;
                x = x->pParent;
                continue;
            }

            if (w->pLeft->color == RB_BLACK)
            {
                w->pRight->color = RB_BLACK;
                w->color = RB_RED;
                RotateLeft(w);
                w = x->pParent->pLeft;
            }
            w->color = x->pParent->color;
            x->pParent->color = RB_BLACK;
            w->pLeft->color = RB_BLACK;
            RotateRight(x->pParent);
            x = m_pRoot;
        }
    }

    x->color = RB_BLACK;
}

bool ERedBlackTree::Remove(unsigned int key)
{
    RBIteratorPtrType* i = Find(key, NULL);
    if (i)
    {
        Remove(i);
        return true;
    }
    return false;
}

void ERedBlackTree::Remove(RBIteratorPtrType* i)
{
    ERedBlackTreeNode* y;
    ERedBlackTreeNode* x;
    ERedBlackTreeNode* z = (ERedBlackTreeNode*)i;
    m_list.Remove(z);

    if (z->pLeft == &m_sentinel || z->pRight == &m_sentinel)
    {
        y = z;
    }
    else
    {
        y = z->pRight;
        while (y->pLeft != &m_sentinel)
        {
            y = y->pLeft;
        }
    }

    if (y->pLeft != &m_sentinel)
    {
        x = y->pLeft;
    }
    else
    {
        x = y->pRight;
    }

    x->pParent = y->pParent;
    if (y->pParent)
    {
        if (y == y->pParent->pLeft)
        {
            y->pParent->pLeft = x;
        }
        else
        {
            y->pParent->pRight = x;
        }
    }
    else
    {
        m_pRoot = x;
    }

    bool swapY = y != z;
    if (swapY)
    {
        z->key = y->key;
        z->value = y->value;
    }

    if (y->color == RB_BLACK)
    {
        RemoveFixup(x);
    }

    if (swapY)
    {
        y->color = z->color;
        y->pLeft = z->pLeft;
        if (y->pLeft != &m_sentinel)
        {
            y->pLeft->pParent = y;
        }
        y->pRight = z->pRight;
        if (y->pRight != &m_sentinel)
        {
            y->pRight->pParent = y;
        }

        y->pParent = z->pParent;
        if (y->pParent)
        {
            if (y->pParent->pRight == z)
            {
                y->pParent->pRight = y;
            }
            else if (y->pParent->pLeft == z)
            {
                y->pParent->pLeft = y;
            }
        }
        if (m_pRoot == z)
        {
            m_pRoot = y;
        }
    }

    delete z;
}

RBIteratorPtrType* ERedBlackTree::Find(unsigned int key, unsigned int* pValue) const
{
    ERedBlackTreeNode* pCurrent = m_pRoot;
    while (pCurrent != &m_sentinel)
    {
        if (key == pCurrent->key)
        {
            if (pValue)
            {
                *pValue = pCurrent->value;
            }
            return (RBIteratorPtrType*)pCurrent;
        }

        pCurrent = key < pCurrent->key ? pCurrent->pLeft : pCurrent->pRight;
    }

    return NULL;
}

RBIteratorPtrType* ERedBlackTree::FindEntry(unsigned int key, unsigned int value) const
{
    for (RBIteratorPtrType* i = Head(); IsValid(i); i = Next(i))
    {
        if (GetKey(i) == key && GetValue(i) == value)
        {
            return i;
        }
    }
    return NULL;
}

void ERedBlackTree::RemoveAll()
{
    m_list.DeleteAll();
    m_pRoot = &m_sentinel;
}

void ERedBlackTree::RemoveValue(unsigned int value)
{
    RBIteratorPtrType* i = Head();
    while (IsValid(i))
    {
        RBIteratorPtrType* next = Next(i);
        if (GetValue(i) == value)
        {
            Remove(i);
        }
        i = next;
    }
}

int ERedBlackTree::GetSize() const { return m_list.GetSize(); }

ERedBlackTree& ERedBlackTree::operator=(const ERedBlackTree& s)
{
    m_list.DeleteAll();
    m_pRoot = &m_sentinel;
    SetValues(s, true);
    return *this;
}

void ERedBlackTree::SetValues(const ERedBlackTree& s, bool allowDuplicates)
{
    for (RBIteratorPtrType* i = s.Head(); IsValid(i); i = Next(i))
    {
        unsigned int key = GetKey(i);
        unsigned int value = GetValue(i);
        if (allowDuplicates)
        {
            Insert(key, value, true);
        }
        else
        {
            SetValue(key, value);
        }
    }
}

bool ERedBlackTree::operator==(const ERedBlackTree& s) const
{
    RBIteratorPtrType* i = Head();
    RBIteratorPtrType* j = s.Head();
    while (IsValid(i))
    {
        if (!IsValid(j))
        {
            return false;
        }
        if (GetKey(i) != GetKey(j))
        {
            return false;
        }
        if (GetValue(i) != GetValue(j))
        {
            return false;
        }
        i = Next(i);
        j = Next(j);
    }
    return !IsValid(j);
}
