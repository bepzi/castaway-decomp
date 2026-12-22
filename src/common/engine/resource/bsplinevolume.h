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
    BSplineVolume()
    {
        m_storedDeltas = false;
        m_morphDirty = true;
        memset(&m_header, 0, sizeof(m_header));
        m_weightList = NULL;
        m_ctrlPntNodeList = NULL;
        m_aaakCtrlPointDeltas = NULL;

        float scale = 0.5f;
        float tension = 0.0f;
        float continuity = 2.0f - tension;
        m_tens = scale * tension;
        m_cont = scale * continuity;
        m_tenscont = m_tens - m_cont;
        m_conttens = m_cont - m_tens;
    }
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
    int GetNumKeyframes() const
    {
        if (!m_ctrlPntNodeList || m_header.numTotalKeys <= 1)
        {
            return 0;
        }
        return m_header.numTotalKeys - 1;
    }
    const float& GetWeight(int key) const { return m_weightList[key]; }
    bool SetWeight(int key, float weight)
    {
        if (m_weightList[key] != weight)
        {
            m_weightList[key] = weight;
            m_morphDirty = true;
            return true;
        }
        return m_morphDirty;
    }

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
