#ifndef COMMON_BASE_CORE_E_SYNCOBJECT_H
#define COMMON_BASE_CORE_E_SYNCOBJECT_H

class ESyncObject
{
public:
    static const unsigned int kWaitForever = 0xFFFFFFFF;

public:
    virtual ~ESyncObject();
    virtual bool Acquire(unsigned int) = 0;
    virtual bool Release() = 0;
    virtual bool Release(unsigned int, unsigned int*);
    ESyncObject();
};

#endif
