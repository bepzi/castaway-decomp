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

static const float kMaxMirrorAngle = 175.0f;
static const int kNumWallVerts = 2 * (EMirrorPortal::kMaxCorners + 1);
static const int kNumVolumeVerts = kNumWallVerts + EMirrorPortal::kMaxCorners;
static const int kNumCircleSegments = 16;

EMirrorPortal::EMirrorPortal() : m_fov(45.0f)
{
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
    delete m_mirrorMatrix;
    m_mirrorMatrix = NULL;
    delete m_prevLookAt;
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

    EMat4 proj;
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
    float angle = acosf(dot);

    if (angle > ANGLE_DTOR(kMaxMirrorAngle))
    {
        zAxis.Set(0.0f, 1.0f, 0.0f);
        axis = 1;
        dot = normal * zAxis;
        angle = acosf(dot);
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
    prc->SetRasterModes(E_RASTER_ALPHABLEND | E_RASTER_GOURAUD, 0);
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

void EMirrorPortal::SelectMirrorShader(ERC* prc)
{
    if (m_mirrorShader)
    {
        m_mirrorShader->GetShader()->Select(prc, 0);
    }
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

        v.vModel = m_corners[which];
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

static inline void SetDebugVert(EGEVert& v, const EVec3& pos, unsigned int r, unsigned int g, unsigned int b)
{
    v.vModel = pos;
    v.vModel.w = 1.0f;

    v.normal[0] = 0;
    v.normal[1] = 0;
    v.normal[2] = 0;
    v.normal[3] = 0;

    v.color[0] = r;
    v.color[1] = g;
    v.color[2] = b;
    v.color[3] = 0xff;
}

void EMirrorPortal::DrawPortal(ERC* prc)
{
    EGEVert verts[kMaxCorners];
    SetDebugVert(verts[0], m_corners[0], 0xff, 0, 0);
    SetDebugVert(verts[1], m_corners[1], 0xff, 0, 0);
    SetDebugVert(verts[2], m_corners[3], 0xff, 0, 0);
    SetDebugVert(verts[3], m_corners[2], 0xff, 0, 0);
    prc->SetAlpha(0.5f);
    prc->TriStrip(verts, kMaxCorners);
}

void EMirrorPortal::DrawOutline(ERC* prc)
{
    EGEVert verts[kMaxCorners + 1];
    for (int i = 0; i < m_numCorners; i++)
    {
        SetDebugVert(verts[i], m_corners[i], 0xff, 0xff, 0xff);
    }
    verts[m_numCorners] = verts[0];
    prc->LineStrip(verts, m_numCorners + 1);
}

void EMirrorPortal::DrawNormal(ERC* prc)
{
    EVec3 center = (m_corners[0] + m_corners[2]) * 0.5f;
    EVec3 normal = (m_corners[1] - m_corners[0]) / (m_corners[2] - m_corners[1]);
    normal.Normalize();

    EGEVert verts[2];
    SetDebugVert(verts[0], center, 0xff, 0xff, 0xff);
    SetDebugVert(verts[1], center + normal, 0xff, 0xff, 0xff);
    prc->LineList(verts, 2);
}

void EMirrorPortal::DrawAxes(ERC* prc, float length)
{
    EVec3 origin = (m_corners[0] + m_corners[2]) * 0.5f;
    EVec3 xAxis = m_corners[1] - m_corners[0];
    EVec3 yAxis = m_corners[2] - m_corners[1];
    EVec3 zAxis = xAxis / yAxis;
    xAxis.Normalize();
    yAxis.Normalize();
    zAxis.Normalize();

    EGEVert verts[6];
    SetDebugVert(verts[0], origin, 0xff, 0, 0);
    SetDebugVert(verts[1], origin + xAxis * length, 0xff, 0, 0);
    SetDebugVert(verts[2], origin, 0, 0xff, 0);
    SetDebugVert(verts[3], origin + yAxis * length, 0, 0xff, 0);
    SetDebugVert(verts[4], origin, 0, 0, 0xff);
    SetDebugVert(verts[5], origin + zAxis * length, 0, 0, 0xff);
    prc->LineList(verts, 6);
}

void EMirrorPortal::DrawVolume(ERC* prc, const EVec3& offset)
{
    EGEVert verts[kNumVolumeVerts];
    for (int i = 0; i < kNumVolumeVerts; i++)
    {
        int corner;
        bool isFar;
        if (i < kNumWallVerts)
        {
            corner = (i / 2) % kMaxCorners;
            isFar = (i & 1) != 0;
        }
        else
        {
            int capVert = i - kNumWallVerts;
            corner = capVert ^ (capVert >> 1);
            isFar = true;
        }

        SetDebugVert(verts[i], m_corners[corner], 0xff, 0xff, 0);
        if (isFar)
        {
            verts[i].vModel += offset;
        }
    }
    prc->SetAlpha(0.5f);
    prc->TriStrip(verts, kNumVolumeVerts);
}

void EMirrorPortal::DrawBoundCircle(ERC* prc)
{
    EVec3 center = (m_corners[0] + m_corners[2]) * 0.5f;
    EVec3 xAxis = m_corners[1] - m_corners[0];
    EVec3 yAxis = m_corners[2] - m_corners[1];
    float radius = (m_corners[0] - center).Mag();
    xAxis.Normalize();
    yAxis.Normalize();

    EGEVert verts[kNumCircleSegments + 1];
    for (int i = 0; i <= kNumCircleSegments; i++)
    {
        float angle = i * (TWO_PI / kNumCircleSegments);
        float x = radius * cosf(angle);
        float y = radius * sinf(angle);
        SetDebugVert(verts[i], center + xAxis * x + yAxis * y, 0xff, 0xff, 0);
    }
    prc->LineStrip(verts, kNumCircleSegments + 1);
}
