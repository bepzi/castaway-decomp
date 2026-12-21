#ifndef TARGET_GAME_SIMULATOR_UTILITY_TAUTOPTR_H
#define TARGET_GAME_SIMULATOR_UTILITY_TAUTOPTR_H

template <class T>
class AUTOPTR
{
public:
    AUTOPTR() : m_ptr(0) {}
    ~AUTOPTR() { Reset(); }
    void CreateInstance()
    {
        Reset();
        m_ptr = T::CreateInstance();
    }
    void Reset()
    {
        T::DestroyInstance(m_ptr);
        m_ptr = 0;
    }
    T* operator->() const { return m_ptr; }
    operator T*() const { return m_ptr; }

private:
    T* m_ptr;
};

#endif
