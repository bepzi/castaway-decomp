#ifndef COMMON_ENGINE_RESOURCE_BSPLINEVOLUME_H
#define COMMON_ENGINE_RESOURCE_BSPLINEVOLUME_H

#include "common/base/core/e_vec3.h"
#include <string.h>

class EFile;

struct _IntVec3
{
    signed short x;
    signed short y;
    signed short z;
};

struct _LatticeCtrlPntNode
{ _IntVec3*** aaakCtrlPoint; };
class EStream;
class EVec3;
struct _IntVec3;
struct _LatticeCtrlPntNode;

struct _latticeheader
{
    char name[128];
    int id;
    int numUCtrlPnt;
    int numVCtrlPnt;
    int numWCtrlPnt;
    int numTotalKeys;
};

class BSplineVolume
{
public:
    static const int kIndexShiftU = 24;
    static const int kIndexShiftV = 16;
    static const int kIndexMask = 0xFF;

public:
    BSplineVolume();
    virtual ~BSplineVolume();
    virtual void Read(EStream& s);
    virtual void Read(EFile* s);
    virtual unsigned int Read(unsigned char* buff);
    virtual void Write(EStream&);
    void Free();
    void* AllocateControlPoints(int iNumUCtrlPoints, int iNumVCtrlPoints, int iNumWCtrlPoints, int size);
    void ParameterizeControlPoints();
    EVec3 ParameterizeVert(EVec3 vert, int& index);
    void GenerateControlPointDeltas();
    void BlendVolumes();
    EVec3 GetPosition(EVec3* pos, int idx) const;
    int GetId() const { return m_header.id; }
    int GetNumKeyframes() const;
    const float& GetWeight(int key) const { return m_weightList[key]; }
    bool SetWeight(int key, float weight);
    static int GetIndexU(int index) { return (index >> kIndexShiftU) & kIndexMask; }
    static int GetIndexV(int index) { return (index >> kIndexShiftV) & kIndexMask; }
    static int GetIndexW(int index) { return index & kIndexMask; }

protected:
    _latticeheader m_header;
    _LatticeCtrlPntNode* m_ctrlPntNodeList;
    _IntVec3*** m_aaakCtrlPointDeltas;

private:
    bool m_storedDeltas;
    bool m_morphDirty;
    float* m_weightList;
    EVec3 m_min;
    EVec3 m_max;
    EVec3 m_invNormalizeVec;
    float m_tens;
    float m_cont;
    float m_tenscont;
    float m_conttens;
};

#endif
