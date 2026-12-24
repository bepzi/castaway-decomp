#ifndef COMMON_BASE_CORE_E_NLATTICE_H
#define COMMON_BASE_CORE_E_NLATTICE_H

#include "common/base/core/e_array.h"
#include "common/base/core/e_vec3.h"

class EStream;
class EVec3;
class TArrayDefaultAllocator;

struct ENLatticePoints
{ TArray<EVec3, TArrayDefaultAllocator> m_controlPoints; };

class ENLattice
{
public:
    ENLattice();
    virtual ~ENLattice();
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    void ProcessControlPoints();
    EVec3 ReflectVector(EVec3 d0, EVec3 d1);
    EVec3 GetProcessPoint(int i, int x, int y, int z);
    void Allocate() { m_controlPointsArray.SetSize(m_nKeys, 0); }
    void Deallocate() { m_controlPointsArray.SetSize(0, 0); }
    void GetDimensions(int& x, int& y, int& z) const
    {
        x = m_nNumXControlPoints;
        y = m_nNumYControlPoints;
        z = m_nNumZControlPoints;
    }

    static const int kVersion = 0;
    static const int kNumBorderControlPoints = 2;

    char m_szName[128];
    int m_nID;
    int m_nNumXControlPoints;
    int m_nNumYControlPoints;
    int m_nNumZControlPoints;
    int m_nKeys;
    TArray<ENLatticePoints, TArrayDefaultAllocator> m_controlPointsArray;
    TArray<ENLatticePoints, TArrayDefaultAllocator> m_processControlPointsArray;
};

#endif
