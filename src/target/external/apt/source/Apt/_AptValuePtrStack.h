#ifndef TARGET_EXTERNAL_APT_SOURCE_APT__APTVALUEPTRSTACK_H
#define TARGET_EXTERNAL_APT_SOURCE_APT__APTVALUEPTRSTACK_H

#include "common/base/e_standard_macros.h"
#include "target/external/apt/include/apt/DogmaAllocator.h"

template <class T>
class AptValuePtrStack
{
public:
    AptValuePtrStack() : m_nElements(0), m_nSize(0), m_aElements(0) {}
    AptValuePtrStack(int nSize) : m_nElements(0), m_nSize(nSize), m_aElements(0)
    { m_aElements = (T**)gpNonGCPoolManager->Allocate(nSize * sizeof(*m_aElements)); }
    ~AptValuePtrStack()
    {
        if (m_aElements)
        {
            gpNonGCPoolManager->Deallocate(m_aElements, m_nSize * sizeof(T*));
        }
    }
    void init(int nSize)
    {
        m_nSize = nSize;
        m_aElements = (T**)gpNonGCPoolManager->Allocate(nSize * sizeof(*m_aElements));
    }
    void shutdown()
    {
        if (m_aElements)
        {
            gpNonGCPoolManager->Deallocate(m_aElements, m_nSize * sizeof(T*));
        }
        m_nSize = 0;
        m_nElements = 0;
        m_aElements = 0;
    }
    int size() { return m_nElements; }
    void push(T* element)
    {
        m_aElements[m_nElements++] = element;
        element->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(120));
    }
    void pop()
    {
        m_aElements[m_nElements - 1]->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(126));
        m_nElements--;
    }
    T* top() { return at(0); }
    T* at(int nIndex) { return m_aElements[m_nElements - nIndex - 1]; }

private:
    int m_nElements;
    int m_nSize;
    T** m_aElements;
};

#endif
