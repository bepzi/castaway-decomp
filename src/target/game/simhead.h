#ifndef TARGET_GAME_SIMHEAD_H
#define TARGET_GAME_SIMHEAD_H
#include <stddef.h>
#include <string.h>

#include "common/base/e_standard_heap.h"

#include "common/engine/graphics/e_3dwindow.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"

class ERC;
class ERShader;
class ESim;
class EVec4;
class cXPerson;
struct structDrawCBparams;

class ESims3DHead
{
public:
    static const float ESims3DHead_yfov;
    static const float ESims3DHead_near;
    static const float ESims3DHead_far;

public:
    virtual ~ESims3DHead();
    virtual void Update();
    virtual void Draw(ERC* prc, structDrawCBparams* params);
    void* operator new(size_t size)
    {
        void* result = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
        memset(result, 0, size);
        return result;
    }
    void operator delete(void* p) { MainHeap()->Free(p); }
    ESims3DHead(ESim* pESim);
    static void InitShaders();
    static void ResetShaders();
    static void ReloadShaders();
    void InitHead(cXPerson* pPerson);

    static const float _p1head_xoff;
    static const float _p1head_yoff;
    static const float _p2head_xoff;
    static const float _p2head_yoff;
    static ERShader* m_pHeadBorder;

protected:
    E3DWindow m_win;
    cXPerson* m_pPerson;
    ESim* m_pESim;
    EMat4 m_mLastOrientMatrix;
    EVec3 m_WDH;
    EVec3 m_pos;
};

#endif
