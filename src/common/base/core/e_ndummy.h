#ifndef COMMON_BASE_CORE_E_NDUMMY_H
#define COMMON_BASE_CORE_E_NDUMMY_H

#include "common/base/core/e_array.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"

class EFile;
struct ENDummyPoint;
class EStream;
class TArrayDefaultAllocator;

class ENDummy
{
public:
    static const int MAX_NAME_SIZE = 64;

public:
    virtual ~ENDummy();
    virtual void Read(EStream& s);
    virtual void Read(EFile* s);
    virtual unsigned int Read(unsigned char* buff);
    virtual void Write(EStream& s);
    ENDummy();

    char m_szName[MAX_NAME_SIZE];
    int m_nID;
    int m_nKeys;
    TArray<ENDummyPoint, TArrayDefaultAllocator> m_dummyPointsArray;
};

struct ENDummyPoint
{
    int m_nTime;
    EVec3 m_position;
    EMat4 m_orientation;
};

#endif
