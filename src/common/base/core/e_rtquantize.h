#ifndef COMMON_BASE_CORE_E_RTQUANTIZE_H
#define COMMON_BASE_CORE_E_RTQUANTIZE_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/irtquantize.h"
#include "common/base/core/ertqnode.h"

struct ERTQCacheNode;
struct ERTQNode;
class EVec3;

struct ERTQCacheNode
{
    unsigned int color;
    int data;
};

class ERTQuantize : public IRTQuantize
{
public:
    static const int kCacheSize = 511;
    static const int kNumChildren = 8;

public:
    virtual bool Init(unsigned int maxColors,
                      unsigned int maxMemUsage,
                      void* (*pfnAlloc)(unsigned int),
                      void (*pfnFree)(void*),
                      bool YUVColorSpace);
    virtual void AddPixel(unsigned char* pixel);
    virtual void Compute();
    virtual int GetPaletteSize();
    virtual void GetPaletteEntry(int index, unsigned char* pal);
    virtual int GetClosestColor(unsigned char* c);
    virtual void Deallocate();
    virtual ~ERTQuantize();
    void operator delete(void* p) { MainHeap()->Free(p); }
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    ERTQuantize();
    static void* DefaultAlloc(unsigned int size);
    static void DefaultFree(void* p);
    void InitializeCube();
    ERTQNode* InitializeNode(unsigned char id, unsigned int level, ERTQNode* parent, const EVec3& vMidColor);
    void FlushAdd(ERTQCacheNode& cn);
    void TransformToYuv(unsigned char* c, EVec3& vYuv);
    void TransformFromYuv(const EVec3& vYuv, unsigned char* c);
    void Classify(const EVec3& vColor, int count);
    void PruneLevel(ERTQNode* node);
    void PruneChild(ERTQNode* node);
    void Reduction();
    void Reduce(ERTQNode* node);
    void MColormap(ERTQNode* node);
    int GetFullPaletteSize();
    void ClosestColor(ERTQNode* node);
    unsigned short AllocNode()
    {
        if (m_nFreeNodeHead == 0)
        {
            return 0;
        }
        unsigned short idx = m_nFreeNodeHead;
        ERTQNode* node = &m_pNodes[idx];
        m_nFreeNodeHead = *(unsigned short*)node;
        return idx;
    }
    void FreeNode(unsigned short idx)
    {
        if (idx)
        {
            ERTQNode* node = &m_pNodes[idx];
            *(unsigned short*)node = m_nFreeNodeHead;
            m_nFreeNodeHead = idx;
        }
    }
    ERTQNode* IndexToNode(unsigned short idx) { return idx ? &m_pNodes[idx] : NULL; }
    unsigned short NodeToIndex(const ERTQNode* node) { return node ? (unsigned short)(node - m_pNodes) : 0; }

protected:
    EMat4 m_mTrans;
    EMat4 m_mInvTrans;
    ERTQCacheNode m_cache[kCacheSize];
    void* (*m_pfnAlloc)(unsigned int);
    void (*m_pfnFree)(void*);
    unsigned short m_root;
    unsigned short m_nFreeNodeHead;
    ERTQNode* m_pNodes;
    unsigned int m_mode;
    unsigned int m_nNodes;
    unsigned int m_maxColors;
    unsigned int m_maxNodes;
    unsigned int m_depth;
    unsigned int m_nPixels;
    unsigned int m_nColors;
    unsigned int m_pruningThreshold;
    unsigned int m_nextPruningThreshold;
    unsigned int m_shift[11];
    unsigned int m_color_number;
    EVec3 m_colormap[256];
    EVec3 m_vColor;
    float m_distance;
    bool m_YUVColorSpace;
};

#endif
