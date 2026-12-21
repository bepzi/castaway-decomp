#ifndef TARGET_EXTERNAL_APT_SOURCE_APT__APTBASEPTRSTACK_H
#define TARGET_EXTERNAL_APT_SOURCE_APT__APTBASEPTRSTACK_H

#include "common/base/e_standard_macros.h"
#include "target/external/apt/include/apt/DogmaAllocator.h"

template <class T>
class AptBasePtrStack
{
public:
    AptBasePtrStack() : m_nElements(0), m_nCapacity(0), m_aElements(0) {}
    ~AptBasePtrStack()
    {
        if (m_aElements)
        {
            gpNonGCPoolManager->Deallocate(m_aElements, m_nCapacity * sizeof(T*));
        }
    }
    void Init(int nCapacity)
    {
        m_nCapacity = nCapacity;
        m_aElements = (T**)gpNonGCPoolManager->Allocate(nCapacity * sizeof(*m_aElements));
    }
    void Shutdown()
    {
        if (m_aElements)
        {
            gpNonGCPoolManager->Deallocate(m_aElements, m_nCapacity * sizeof(T*));
        }
        m_nCapacity = 0;
        m_nElements = 0;
        m_aElements = 0;
    }
    int GetSize() const { return m_nElements; }
    void Push(T* element)
    {
        m_aElements[m_nElements++] = element;
        element->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(138));
    }
    void PushNoInc(T* pValue) { m_aElements[m_nElements++] = pValue; }
    void Pop()
    {
        if (m_nElements > 0)
        {
            m_aElements[m_nElements - 1]->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(160));
            m_nElements--;
        }
    }
    void Pop(const int nItems)
    {
        if (m_nElements >= nItems)
        {
            for (int iLoop = 1; iLoop <= nItems; iLoop++)
            {
                m_aElements[m_nElements - iLoop]->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(180));
            }
            m_nElements -= nItems;
        }
    }
    void PopNoDec()
    {
        if (m_nElements > 0)
        {
            m_nElements--;
        }
    }
    void PopAndPush(const int nItems, T* element)
    {
        if (m_nElements >= nItems)
        {
            element->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(211));
            for (int iLoop = 1; iLoop <= nItems; iLoop++)
            {
                m_aElements[m_nElements - iLoop]->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(220));
            }
            m_aElements[m_nElements - nItems] = element;
            m_nElements -= nItems - 1;
        }
    }
    void SafePop(const int nItems)
    {
        if (nItems > 0 && m_nElements >= nItems)
        {
            for (int iLoop = 1; iLoop <= nItems; iLoop++)
            {
                m_aElements[m_nElements - iLoop]->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(251));
            }
            m_nElements -= nItems;
        }
    }
    T* Top() { return At(0); }
    T* At(int nIndex) const { return m_aElements[m_nElements - nIndex - 1]; }

private:
    int m_nElements;
    int m_nCapacity;
    T** m_aElements;
};

#endif
