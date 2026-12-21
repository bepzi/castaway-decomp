#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec4.h"
#include "common/base/core/e_bound3.h"

class EDebugAxis
{
public:
    EMat4 mOrient;
    float size;
};

class EDebugSphere
{
public:
    EVec3 vCenter;
    float rad;
    EVec4 vColor;
};

class EDebugVector
{
public:
    EVec3 vStart;
    EVec3 vEnd;
    EVec4 vColor;
};

class EDebugWireBox
{
public:
    EBound3 bbox;
    EVec4 vColor;
};

class EDebugPrim
{
public:
    EDebugPrim();
    void Update();

protected:
    int m_nVectors;
    EDebugVector m_vectors[8];
    int m_nSpheres;
    EDebugSphere m_spheres[8];
    int m_nAxes;
    EDebugAxis m_axes[8];
    int m_nWireBoxes;
    EDebugWireBox m_wireboxes[8];
};

EDebugPrim _debugprim;

EDebugPrim::EDebugPrim() { Update(); }

void EDebugPrim::Update()
{
    m_nWireBoxes = 0;
    m_nSpheres = 0;
    m_nVectors = 0;
    m_nAxes = 0;
}
