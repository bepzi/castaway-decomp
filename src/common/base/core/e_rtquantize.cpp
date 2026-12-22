#include "common/base/core/e_rtquantize.h"
#include "common/base/core/e_math.h"
#include <EABase/eabase.h>
#include <float.h>

ERTQuantize::ERTQuantize()
{
    m_mode = kModeUninitialized;
    m_nFreeNodeHead = 1;
    m_pNodes = NULL;
}

ERTQuantize::~ERTQuantize() { Deallocate(); }

void ERTQuantize::Deallocate()
{
    if (m_pNodes)
    {
        m_pfnFree(m_pNodes);
        m_pNodes = NULL;
    }
    m_nFreeNodeHead = 1;
}

bool ERTQuantize::Init(unsigned int maxColors,
                       unsigned int maxMemUsage,
                       void* (*pfnAlloc)(unsigned int),
                       void (*pfnFree)(void*),
                       bool YUVColorSpace)
{
    EVec3 vTrans;
    EVec3 vScale;
    Deallocate();

    if (pfnAlloc && pfnFree)
    {
        m_pfnAlloc = pfnAlloc;
        m_pfnFree = pfnFree;
    }
    else
    {
        m_pfnAlloc = DefaultAlloc;
        m_pfnFree = DefaultFree;
    }

    m_maxColors = maxColors < kMaxColors ? maxColors : kMaxColors;
    m_maxNodes = maxMemUsage / sizeof(ERTQNode) - 1;
    m_pNodes = (ERTQNode*)m_pfnAlloc(m_maxNodes * sizeof(*m_pNodes));
    if (!m_pNodes)
    {
        return false;
    }

    m_nFreeNodeHead = 1;
    for (unsigned short i = 1; i < m_maxNodes; i++)
    {
        unsigned short* pNode = (unsigned short*)&m_pNodes[i];
        *pNode = i < m_maxNodes - 1 ? i + 1 : 0;
    }
    m_nNodes = 0;

    m_mTrans.Id();
    vTrans.x = 0.0f;
    vTrans.y = 127.5f;
    vTrans.z = 127.5f;
    vScale.x = 1.0f;
    vScale.y = 1.0f / 3.0f;
    vScale.z = 1.0f / 3.0f;

    m_mTrans[0][0] = 0.299f;
    m_mTrans[1][0] = 0.587f;
    m_mTrans[2][0] = 0.114f;
    m_mTrans[0][1] = -0.1474f;
    m_mTrans[1][1] = -0.2895f;
    m_mTrans[2][1] = 0.4369f;
    m_mTrans[0][2] = 0.615f;
    m_mTrans[1][2] = -0.515f;
    m_mTrans[2][2] = -0.1f;
    m_mTrans.PostTranslate(vTrans);
    m_mTrans.PostScale(vScale);
    m_mInvTrans.Invert(m_mTrans);

    InitializeCube();
    for (int cc = 0; cc < kCacheSize; cc++)
    {
        m_cache[cc].data = 0;
    }

    m_YUVColorSpace = YUVColorSpace;
    m_mode = kModeAddPixels;
    return true;
}

void* ERTQuantize::DefaultAlloc(unsigned int size) { return MainHeap()->MallocWrapper(size, 0); }

void ERTQuantize::DefaultFree(void* p) { MainHeap()->Free(p); }

void ERTQuantize::InitializeCube()
{
    ERTQNode* pRoot;
    m_depth = kMaxDepth;
    unsigned int number_pixels = -1;
    unsigned int max_shift = 40;
    while (number_pixels)
    {
        number_pixels >>= 1;
        max_shift--;
    }

    for (unsigned int level = 0; level <= m_depth; level++)
    {
        m_shift[level] = max_shift;
        if (max_shift)
        {
            max_shift--;
        }
    }

    pRoot = InitializeNode(0, 0, NULL, EVec3(256.0f));
    m_root = NodeToIndex(pRoot);
    pRoot->parent = m_root;
    pRoot->number_colors = -1;
    m_nColors = 0;
}

ERTQNode* ERTQuantize::InitializeNode(unsigned char id, unsigned int level, ERTQNode* parent, const EVec3& vMidColor)
{
    ERTQNode* node = IndexToNode(AllocNode());
    m_nNodes++;
    node->parent = NodeToIndex(parent);
    for (int i = 0; i < ERTQNode::kNumChildren; i++)
    {
        node->child[i] = 0;
    }

    node->id = id;
    node->level = level;
    node->children = 0;
    node->vMidColor = vMidColor;

    node->number_colors = 0;
    node->number_unique = 0;
    node->vTotalColor = EVec3(0.0f);
    return node;
}

void ERTQuantize::AddPixel(unsigned char* pixel)
{
    unsigned int packedColor = pixel[0] | (pixel[1] << 8) | (pixel[2] << 16);
    ERTQCacheNode& cn = m_cache[packedColor % kCacheSize];
    if (cn.color == packedColor)
    {
        cn.data++;
        return;
    }

    if (cn.data)
    {
        FlushAdd(cn);
    }
    cn.color = packedColor;
    cn.data = 1;
}

void ERTQuantize::FlushAdd(ERTQCacheNode& cn)
{
    unsigned char color[3];
    EVec3 vYuv;
    color[0] = cn.color;
    color[1] = cn.color >> 8;
    color[2] = cn.color >> 16;
    TransformToYuv(color, vYuv);
    Classify(vYuv, cn.data);
}

void ERTQuantize::TransformToYuv(unsigned char* c, EVec3& vYuv)
{
    EA_ALIGNED(EVec3, vInColor, 4);
    if (m_YUVColorSpace)
    {
        vInColor.x = c[0];
        vInColor.y = c[1];
        vInColor.z = c[2];
        vYuv = vInColor * m_mTrans;
        vYuv.Clamp(0.0f, 255.0f);
    }
    else
    {
        vYuv.x = c[0];
        vYuv.y = c[1];
        vYuv.z = c[2];
    }
}

void ERTQuantize::TransformFromYuv(const EVec3& vYuv, unsigned char* c)
{
    if (m_YUVColorSpace)
    {
        EA_ALIGNED(EVec3, vOutColor, 4) = vYuv * m_mInvTrans;
        vOutColor.Clamp(0.0f, 255.0f);
        c[0] = (unsigned char)vOutColor.x;
        c[1] = (unsigned char)vOutColor.y;
        c[2] = (unsigned char)vOutColor.z;
    }
    else
    {
        c[0] = (unsigned char)ECLAMP(vYuv[0], 0.0f, 255.0f);
        c[1] = (unsigned char)ECLAMP(vYuv[1], 0.0f, 255.0f);
        c[2] = (unsigned char)ECLAMP(vYuv[2], 0.0f, 255.0f);
    }
}

void ERTQuantize::Classify(const EVec3& vColor, int count)
{
    while (m_nNodes >= m_maxNodes - kMaxDepth)
    {
        PruneLevel(IndexToNode(m_root));
        m_depth--;
    }

    ERTQNode* node = IndexToNode(m_root);
    for (unsigned int level = 1; level <= m_depth; level++)
    {
        unsigned char id = (vColor.x > node->vMidColor.x ? 1 : 0) | (vColor.y > node->vMidColor.y ? 1 : 0) << 1 |
                           (vColor.z > node->vMidColor.z ? 1 : 0) << 2;
        if (node->child[id] == 0)
        {
            node->children |= 1 << id;
            EVec3 vMidColor;
            float bisect = 256.0f / (1 << level);
            for (int m = 0; m < 3; m++)
            {
                vMidColor[m] = node->vMidColor[m] + ((id & (1 << m)) ? bisect : -bisect);
            }

            node->child[id] = NodeToIndex(InitializeNode(id, level, node, vMidColor));
            if (node->child[id] == 0)
            {
                return;
            }

            if (level == m_depth)
            {
                m_nColors++;
            }
        }

        node = IndexToNode(node->child[id]);
        node->number_colors += count << m_shift[level];
    }

    node->number_unique += count;
    node->vTotalColor += vColor * count;
}

void ERTQuantize::PruneLevel(ERTQNode* node)
{
    if (node->children)
    {
        for (unsigned int id = 0; id < ERTQNode::kNumChildren; id++)
        {
            if (node->children & (1 << id))
            {
                PruneLevel(IndexToNode(node->child[id]));
            }
        }
    }

    if (node->level == m_depth)
    {
        PruneChild(node);
    }
}

void ERTQuantize::PruneChild(ERTQNode* node)
{
    ERTQNode* parent = IndexToNode(node->parent);
    parent->children &= ~(1 << node->id);
    parent->child[node->id] = 0;
    parent->number_unique += node->number_unique;
    parent->vTotalColor += node->vTotalColor;
    m_nNodes--;
    FreeNode(NodeToIndex(node));
}

void ERTQuantize::Compute()
{
    for (int cc = 0; cc < kCacheSize; cc++)
    {
        ERTQCacheNode& cn = m_cache[cc];
        if (cn.data)
        {
            FlushAdd(cn);
        }
        cn.data = -1;
    }

    Reduction();
    m_nColors = 0;
    MColormap(IndexToNode(m_root));
    m_mode = kModeComputed;
}

void ERTQuantize::Reduction()
{
    if (m_nColors <= m_maxColors)
    {
        return;
    }

    m_nextPruningThreshold = 1;
    while (m_nColors > m_maxColors)
    {
        m_pruningThreshold = m_nextPruningThreshold;
        m_nextPruningThreshold = -1;
        m_nColors = 0;
        Reduce(IndexToNode(m_root));
    }
}

void ERTQuantize::Reduce(ERTQNode* node)
{
    if (node->children)
    {
        for (unsigned int id = 0; id < ERTQNode::kNumChildren; id++)
        {
            if (node->children & (1 << id))
            {
                Reduce(IndexToNode(node->child[id]));
            }
        }
    }

    if (node->number_unique)
    {
        m_nColors++;
    }

    if (node->number_colors < m_nextPruningThreshold && node->number_colors > m_pruningThreshold)
    {
        m_nextPruningThreshold = node->number_colors;
    }

    if (node->number_colors <= m_pruningThreshold)
    {
        PruneChild(node);
    }
}

void ERTQuantize::MColormap(ERTQNode* node)
{
    if (node->children)
    {
        for (unsigned int id = 0; id < ERTQNode::kNumChildren; id++)
        {
            if (node->children & (1 << id))
            {
                MColormap(IndexToNode(node->child[id]));
            }
        }
    }

    if (!node->number_unique)
    {
        return;
    }

    float unique = node->number_unique;
    m_colormap[m_nColors] = node->vTotalColor / unique;
    node->color_number = m_nColors++;
}

int ERTQuantize::GetPaletteSize() { return m_nColors; }

int ERTQuantize::GetFullPaletteSize() { return m_maxColors; }

void ERTQuantize::GetPaletteEntry(int index, unsigned char* pal)
{
    if (index < (int)m_nColors)
    {
        TransformFromYuv(m_colormap[index], pal);
    }
    else
    {
        pal[0] = 0;
        pal[1] = 0;
        pal[2] = 0;
    }
}

int ERTQuantize::GetClosestColor(unsigned char* c)
{
    unsigned int packedColor = c[0] | (c[1] << 8) | (c[2] << 16);
    unsigned int hashedColor = packedColor % kCacheSize;
    ERTQCacheNode& cn = m_cache[hashedColor];
    if (cn.color != packedColor || cn.data == -1)
    {
        EVec3 vColor;
        TransformToYuv(c, vColor);

        if (m_nColors <= 16)
        {
            float mindistance = (m_colormap[0] - vColor).MagSq();
            unsigned int closest = 0;
            for (unsigned int i = 1; i < m_nColors; i++)
            {
                float dist = (m_colormap[i] - vColor).MagSq();
                if (dist < mindistance)
                {
                    mindistance = dist;
                    closest = i;
                }
            }
            m_color_number = closest;
        }
        else
        {
            ERTQNode* node = IndexToNode(m_root);
            while (true)
            {
                unsigned int id = (vColor[0] > node->vMidColor[0] ? 1 : 0) |
                                  (vColor[1] > node->vMidColor[1] ? 1 : 0) << 1 |
                                  (vColor[2] > node->vMidColor[2] ? 1 : 0) << 2;
                if (!(node->children & (1 << id)))
                {
                    break;
                }
                node = IndexToNode(node->child[id]);
            }

            m_vColor = vColor;
            m_distance = FLT_MAX;
            ClosestColor(IndexToNode(node->parent));
        }

        cn.color = packedColor;
        cn.data = m_color_number;
    }

    return cn.data;
}

void ERTQuantize::ClosestColor(ERTQNode* node)
{
    if (node->children)
    {
        for (unsigned int id = 0; id < ERTQNode::kNumChildren; id++)
        {
            if (node->children & (1 << id))
            {
                ClosestColor(IndexToNode(node->child[id]));
            }
        }
    }

    if (node->number_unique)
    {
        EVec3& vColor = m_colormap[node->color_number];
        EVec3 d = vColor - m_vColor;
        float distance = d.MagSq();
        if (distance < m_distance)
        {
            m_distance = distance;
            m_color_number = node->color_number;
        }
    }
}
