#include "common/engine/graphics/e_mirrorportal.h"
#include "common/engine/resource/e_rshader.h"
#include "common/base/e_standard_heap.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec4.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/allocpoolmanager.h"
#include "common/engine/graphics/egevert.h"
#include "common/base/e_standard_macros.h"

static const float kMaxMirrorAngle = 3.054326f;

EMirrorPortal::EMirrorPortal()
{
    m_fov = 45.0f;
    m_verts = NULL;
    m_numCorners = kMaxCorners;
    m_prevLookAt = NULL;
    m_mirrorMatrix = NULL;
    m_mirrorShader = NULL;
    m_fNearPlane = 0.0001f;
    m_fFarPlane = 1000.0f;
    m_isRendering = false;

    m_verts = (EGEVert*)MainHeap()->MallocAlignedWrapper(kMaxCorners * sizeof(*m_verts), 16, 0, 0);
    m_mirrorMatrix = new EMat4;
    m_prevLookAt = new EMat4;
}

EMirrorPortal::~EMirrorPortal()
{
    if (m_mirrorShader)
    {
        m_mirrorShader->DelRef();
        m_mirrorShader = NULL;
    }
    MainHeap()->Free(m_verts);
    MainHeap()->Free(m_mirrorMatrix);
    m_mirrorMatrix = NULL;
    MainHeap()->Free(m_prevLookAt);
    m_prevLookAt = NULL;
}

void EMirrorPortal::SetNumCorners(int numCorners) { m_numCorners = numCorners; }

void EMirrorPortal::SetCorner(int i, const EVec3& v) { m_corners[i] = v; }

void EMirrorPortal::SetMirrorShader(unsigned int shaderId)
{
    if (m_mirrorShader)
    {
        m_mirrorShader->DelRef();
        m_mirrorShader = NULL;
    }
    m_mirrorShader = _shaderman.AddRef(shaderId, NULL, 0);
}

void EMirrorPortal::StartRendering(E3DWindow& win, ERC* prc)
{
    EMat4 proj;
    if (m_isRendering)
    {
        return;
    }

    m_isRendering = true;
    CalcMirrorMatrix();
    BuildPortalGeometry();
    PushPortal(win);

    InitRC(prc);
    prc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f), EVec2(0.0f), EVec4(1.0f), 0.0f);

    proj.Projection(m_fov * _pGfx->GetScreenYSize() / _pGfx->GetScreenXSize(), _pGfx->GetScreenAspect(), m_fNearPlane,
                    m_fFarPlane);
    prc->ProjectionMatrix(&proj);
    prc->ModelMatrixId();
    prc->TriStrip(m_verts, kMaxCorners);
    win.Select(prc);
}

void EMirrorPortal::StopRendering(E3DWindow& win, ERC* prc)
{
    if (!m_isRendering)
    {
        return;
    }

    PopPortal(win);
    win.Select(prc);
    InitRC(prc);
    prc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);

    if (m_mirrorShader)
    {
        m_mirrorShader->GetShader()->Select(prc, 0);
        prc->ZTest(true, E_ZTEST_LEQUAL, 0, 0);
        prc->ModelMatrixId();
        prc->TriStrip(m_verts, kMaxCorners);
    }
    m_isRendering = false;
}

void EMirrorPortal::CalcMirrorMatrix()
{
    EVec3 normal = (m_corners[1] - m_corners[0]) / (m_corners[2] - m_corners[1]);
    normal.Normalize();

    EVec3 zAxis;
    zAxis.Set(0.0f, 0.0f, 1.0f);
    unsigned char axis = 2;
    float dot = normal * zAxis;
    float angle = acos(dot);

    if (angle > kMaxMirrorAngle)
    {
        zAxis.Set(0.0f, 1.0f, 0.0f);
        axis = 1;
        dot = normal * zAxis;
        angle = acos(dot);
    }

    EVec3 rotAxis = normal / zAxis;
    rotAxis.Normalize();

    EMat4 thereMatrix;
    thereMatrix.Rotate(rotAxis, angle);
    thereMatrix.PreTranslate(-m_corners[0]);
    EVec3 scale(1.0f);
    scale[axis] = -1.0f;
    thereMatrix.PostScale(scale);

    EMat4 backMatrix;
    backMatrix.Rotate(rotAxis, -angle);
    backMatrix.PostTranslate(m_corners[0]);
    *m_mirrorMatrix = thereMatrix * backMatrix;
}

void EMirrorPortal::InitRC(ERC* prc)
{
    prc->Texture(NULL, 0);
    prc->SetGeometryModes(0);
    prc->SetRasterModes(E_RASTER_ALPHABLEND | E_RASTER_UNKNOWN3, 0);
    prc->SetBlendMode(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST, 0.0f, 0);
    prc->ZTest(true, E_ZTEST_ALWAYS, 0, 0);
    prc->AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
    prc->SetCombineMode(E_COMBINE_MODULATE, 0);
}

#pragma push
#ifdef FORCE_WII_MATCH
#pragma opt_propagation off
#endif
void EMirrorPortal::PushPortal(E3DWindow& win)
{
    const EMat4& lookAt = win.m_mLookAt;
    *m_prevLookAt = lookAt;
    win.SetLookAt(EMat4(*m_mirrorMatrix, lookAt));
}
#pragma pop

void EMirrorPortal::PopPortal(E3DWindow& win)
{
    EMat4* prev = m_prevLookAt;
    win.m_mLookAt = *prev;
    win.m_mLookAtPos.Invert(*prev);
    win.LookAtMatrixChanged();
}

void EMirrorPortal::BuildPortalGeometry()
{
    for (int i = 0; i < m_numCorners; i++)
    {
        EGEVert& v = m_verts[i];
        int which;
        switch (i)
        {
            case 3:
                which = 2;
                break;
            case 2:
                which = 3;
                break;
            default:
                which = i;
                break;
        }

        v.vModel.x = m_corners[which].x;
        v.vModel.y = m_corners[which].y;
        v.vModel.z = m_corners[which].z;
        v.vModel.w = 1.0f;

        v.normal[0] = 0;
        v.normal[1] = 0;
        v.normal[2] = 0;
        v.normal[3] = 0;

        v.color[0] = 0;
        v.color[1] = 0;
        v.color[2] = 0;
        v.color[3] = 0xff;
    }

    m_verts[0].tc.x = 0.0f;
    m_verts[0].tc.y = 0.0f;
    m_verts[1].tc.x = 1.0f;
    m_verts[1].tc.y = 0.0f;
    m_verts[2].tc.x = 0.0f;
    m_verts[2].tc.y = 1.0f;
    m_verts[3].tc.x = 1.0f;
    m_verts[3].tc.y = 1.0f;
}
