#ifndef COMMON_BASE_CORE_BITFLAGS_H
#define COMMON_BASE_CORE_BITFLAGS_H

template <class T>
class BitFlags
{
public:
    BitFlags() { value = 0; }
    BitFlags(T v) { value = v; }
    BitFlags(const BitFlags& other) { value = other.value; }
    ~BitFlags() {}

    BitFlags& operator=(const BitFlags& other)
    {
        value = other.value;
        return *this;
    }
    BitFlags& operator=(T v)
    {
        value = v;
        return *this;
    }

    void clear() { value = 0; }
    void setMask(T mask) { value |= mask; }
    void clearMask(T mask) { value &= ~mask; }
    void setFlag(int i) { value |= 1 << i; }
    void setFlag(int i, bool b)
    {
        if (b)
        {
            value |= 1 << i;
        }
        else
        {
            clearFlag(i);
        }
    }
    void clearFlag(int i) { value &= ~(1 << i); }
    bool testFlag(int i) const { return ((T)value & ((T)1 << i)) != 0; }
    bool operator[](int i) const;
    operator T() const { return value; }

    T value;
};

template <class T>
bool BitFlags<T>::operator[](int i) const
{ return testFlag(i); }

#endif
