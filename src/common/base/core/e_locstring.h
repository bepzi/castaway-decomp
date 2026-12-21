#ifndef COMMON_BASE_CORE_E_LOCSTRING_H
#define COMMON_BASE_CORE_E_LOCSTRING_H

class ELocString
{
public:
    operator const unsigned short*() const
    {
        if (ptr)
        {
            return *ptr;
        }
        return 0;
    }
    const unsigned short* c_str() const
    {
        if (ptr)
        {
            return *ptr;
        }
        return 0;
    }
    void SetPtr(const unsigned short* const* p) { ptr = p; }
    bool IsValid() const { return ptr != 0; }

private:
    const unsigned short* const* ptr;
};

#endif
