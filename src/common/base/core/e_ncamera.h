#ifndef COMMON_BASE_CORE_E_NCAMERA_H
#define COMMON_BASE_CORE_E_NCAMERA_H

#include "common/base/core/e_array.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"

class EFile;
struct ENCameraPoint;
class EStream;
class TArrayDefaultAllocator;

class ENCamera
{
public:
    virtual ~ENCamera();
    virtual void Read(EStream& s);
    virtual void Read(EFile* s);
    virtual unsigned int Read(unsigned char* buff);
    virtual void Write(EStream& s);
    ENCamera();
    void Init(const char* szName, int nID, int nKeys);
    void Allocate() { m_cameraPointsArray.SetSize(m_nKeys, 0); }
    void Deallocate() { m_cameraPointsArray.SetSize(0, 0); }

    static const int kVersion = 0;

    char m_szName[64];
    int m_nID;
    int m_nKeys;
    TArray<ENCameraPoint, TArrayDefaultAllocator> m_cameraPointsArray;
};

struct ENCameraPoint
{
    int m_nTime;
    EVec3 m_position;
    EMat4 m_orientation;
    float m_fFOV;
    float m_fTargetDistance;
    float m_fNearRange;
    float m_fFarRange;
};

#endif
