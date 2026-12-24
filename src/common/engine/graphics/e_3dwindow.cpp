#include "common/engine/graphics/e_3dwindow.h"
#include <EABase/eabase.h>
#include "common/engine/graphics/e_texture.h"
#include "common/engine/graphics/e_dl.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/base/core/e_math.h"
#include "common/base/core/e_boundsphere.h"
#include "common/engine/utility/quad.h"

inline void dummyTrace(const char*, ...) {}

static const float kMaxFadePlane = 3.2f;
static const float kMinRaySlope = 0.1736f;

E3DWindow::E3DWindow()
{
    m_mProjection.Id();
    m_mLookAt.Id();
    m_mLookAtDotProjection.Id();
    m_frustumType = E_FRUSTUM_FULL;
    m_rViewportIn = m_rIn;
    m_rViewportOut = m_rOut;
    m_fovY = 0.0f;
    m_aspectRatio = 1.0f;
}

void E3DWindow::SetProjection(float fovYDegrees, float aspect, float nearPlane, float farPlane)
{
    EMat4 mProj;
    mProj.Projection(fovYDegrees, aspect, nearPlane, farPlane);

    m_fovY = fovYDegrees;
    m_aspectRatio = aspect;
    m_nearPlane = nearPlane;
    m_fadePlane = kMaxFadePlane;
    if (nearPlane < kMaxFadePlane)
    {
        m_fadePlane = nearPlane;
    }
    m_farPlane = farPlane;

    m_mProjection = mProj;
    ProjectionMatrixChanged();
}

static inline void NormalizeProjection(const EMat4& mProj, EMat4& mNormalized)
{
    mNormalized = mProj;
    mNormalized[0] *= 0.5f;
    mNormalized[1] *= -0.5f;
    mNormalized[3].x *= 0.5f;
    mNormalized[3].x += 0.5f;
    mNormalized[3].y *= -0.5f;
    mNormalized[3].y += 0.5f;
}

void E3DWindow::SetOrthoProjection(float width, float height, float nearPlane, float farPlane)
{ SetOrthoProjection(0.0f, width, height, 0.0f, nearPlane, farPlane); }

void E3DWindow::SetOrthoProjectionForUIHD(float left,
                                          float right,
                                          float bottom,
                                          float top,
                                          float nearPlane,
                                          float farPlane,
                                          float scale_x,
                                          float scale_y,
                                          float scale_z,
                                          float scale_x_correction,
                                          float scale_y_correction)
{
    EMat4 mProj;
    EMat4 mat;
    EMat4 mat2;
    mProj.Ortho(left, right, bottom, top, nearPlane, farPlane);

    mat = mat2.Scale(scale_x, scale_y, scale_z);
    mProj = mat * mProj;
    mat = mat2.Scale(scale_x_correction, scale_y_correction, 1.0f);
    mProj = mProj * mat;

    m_fovY = 0.0f;
    m_aspectRatio = (right - left) / (bottom - top);
    m_nearPlane = nearPlane;
    m_fadePlane = nearPlane;
    m_farPlane = farPlane;

    m_mProjection = mProj;
    ProjectionMatrixChanged();

    NormalizeProjection(m_mProjection, m_mProjectionNormalized);
}

void E3DWindow::SetOrthoProjection(float left, float right, float bottom, float top, float nearPlane, float farPlane)
{
    EMat4 mProj;
    mProj.Ortho(left, right, bottom, top, nearPlane, farPlane);

    m_nearPlane = nearPlane;
    m_fovY = 0.0f;
    m_fadePlane = nearPlane;
    m_farPlane = farPlane;
    m_aspectRatio = (right - left) / (bottom - top);

    m_mProjection = mProj;
    ProjectionMatrixChanged();

    NormalizeProjection(m_mProjection, m_mProjectionNormalized);
}

void E3DWindow::SetLookAt(const EMat4& mLookAt)
{
    m_mLookAt = mLookAt;
    m_mLookAtPos.Invert(mLookAt);
    LookAtMatrixChanged();
}

void E3DWindow::SetLookAt(const EVec3& eye, const EVec3& target, const EVec3& up)
{
    m_mLookAtPos.LookAtPos(eye, target, up);
    m_mLookAt.Invert(m_mLookAtPos);
    LookAtMatrixChanged();
}

void E3DWindow::SetViewport(const TRect<float>& rect)
{
    m_rViewportIn = rect;
    SetClip(rect);
    CalcViewport();
}

void E3DWindow::CalcViewport()
{
    InToOut(m_rViewportIn.left, m_rViewportIn.top, m_rViewportOut.left, m_rViewportOut.top);
    InToOut(m_rViewportIn.right, m_rViewportIn.bottom, m_rViewportOut.right, m_rViewportOut.bottom);
    CalcViewportStructures();
}

void E3DWindow::CalcViewportInput()
{
    OutToIn(m_rViewportOut.left, m_rViewportOut.top, m_rViewportIn.left, m_rViewportIn.top);
    OutToIn(m_rViewportOut.right, m_rViewportOut.bottom, m_rViewportIn.right, m_rViewportIn.bottom);
    CalcViewportStructures();
}

static inline void CalcBoxOffsets(const EVec3& v, unsigned char* nearOffsets, unsigned char* farOffsets)
{
    for (int i = 0; i < 3; i++)
    {
        int lo = i * 4;
        if (v[i] >= 0.0f)
        {
            nearOffsets[i] = lo;
            farOffsets[i] = lo + sizeof(EVec3);
        }
        else
        {
            nearOffsets[i] = lo + sizeof(EVec3);
            farOffsets[i] = lo;
        }
    }
}

void E3DWindow::CalcViewportStructures()
{
    _pGfx->ComputeViewport(m_vpIn, m_rViewportIn);
    _pGfx->ComputeViewport(m_vpOut, m_rViewportOut);
    float z = _pGfx->GetNearZVal();
    EVec4 vcam;
    EVec3 off(m_vpIn.vOffset.x, m_vpIn.vOffset.y, m_vpIn.vOffset.z);
    EVec3 scale(1.0f / m_vpIn.vScale.x, 1.0f / m_vpIn.vScale.y, 1.0f / m_vpIn.vScale.z);

    vcam = EVec4((m_rClipIn.left - off.x) * scale.x, (m_rClipIn.top - off.y) * scale.y, (z - off.z) * scale.z, 1.0f);
    m_corners[E_VIEW_UPPER_LEFT] = vcam * m_mProjectionInv;
    vcam = EVec4((m_rClipIn.right - off.x) * scale.x, (m_rClipIn.top - off.y) * scale.y, (z - off.z) * scale.z, 1.0f);
    m_corners[E_VIEW_UPPER_RIGHT] = vcam * m_mProjectionInv;
    vcam = EVec4((m_rClipIn.left - off.x) * scale.x, (m_rClipIn.bottom - off.y) * scale.y, (z - off.z) * scale.z, 1.0f);
    m_corners[E_VIEW_LOWER_LEFT] = vcam * m_mProjectionInv;
    vcam =
        EVec4((m_rClipIn.right - off.x) * scale.x, (m_rClipIn.bottom - off.y) * scale.y, (z - off.z) * scale.z, 1.0f);
    m_corners[E_VIEW_LOWER_RIGHT] = vcam * m_mProjectionInv;

    EA_ALIGNED(EVec3, v, 4);
    float d;

    if (m_frustumType != E_FRUSTUM_UPPER_RIGHT)
    {
        v = m_corners[E_VIEW_UPPER_LEFT] / m_corners[E_VIEW_LOWER_LEFT];
        v = v.Normalize();
        v = m_mLookAtPos.VectorRotate(v);
        d = v.x * m_lookPos.x + v.y * m_lookPos.y + v.z * m_lookPos.z;
        m_clipPlanes[E_CLIP_LEFT] = EVec4(v, -d);
        CalcBoxOffsets(v, m_nearOffsets[E_CLIP_LEFT], m_farOffsets[E_CLIP_LEFT]);

        v = m_corners[E_VIEW_LOWER_LEFT] / m_corners[E_VIEW_LOWER_RIGHT];
        v = v.Normalize();
        v = m_mLookAtPos.VectorRotate(v);
        d = v.x * m_lookPos.x + v.y * m_lookPos.y + v.z * m_lookPos.z;
        m_clipPlanes[E_CLIP_BOTTOM] = EVec4(v, -d);
        CalcBoxOffsets(v, m_nearOffsets[E_CLIP_BOTTOM], m_farOffsets[E_CLIP_BOTTOM]);
    }

    if (m_frustumType != E_FRUSTUM_LOWER_LEFT)
    {
        v = m_corners[E_VIEW_LOWER_RIGHT] / m_corners[E_VIEW_UPPER_RIGHT];
        v = v.Normalize();
        v = m_mLookAtPos.VectorRotate(v);
        d = v.x * m_lookPos.x + v.y * m_lookPos.y + v.z * m_lookPos.z;
        m_clipPlanes[E_CLIP_RIGHT] = EVec4(v, -d);
        CalcBoxOffsets(v, m_nearOffsets[E_CLIP_RIGHT], m_farOffsets[E_CLIP_RIGHT]);

        v = m_corners[E_VIEW_UPPER_RIGHT] / m_corners[E_VIEW_UPPER_LEFT];
        v = v.Normalize();
        v = m_mLookAtPos.VectorRotate(v);
        d = v.x * m_lookPos.x + v.y * m_lookPos.y + v.z * m_lookPos.z;
        m_clipPlanes[E_CLIP_TOP] = EVec4(v, -d);
        CalcBoxOffsets(v, m_nearOffsets[E_CLIP_TOP], m_farOffsets[E_CLIP_TOP]);
    }

    v = m_mLookAtPos.VectorRotate(EVec3(0.0f, 0.0f, -1.0f));
    d = v.x * m_lookPos.x + v.y * m_lookPos.y + v.z * m_lookPos.z;
    m_clipPlanes[E_CLIP_NEAR] = EVec4(v, -d);
    CalcBoxOffsets(v, m_nearOffsets[E_CLIP_NEAR], m_farOffsets[E_CLIP_NEAR]);

    switch (m_frustumType)
    {
        case E_FRUSTUM_FULL:
            break;
        case E_FRUSTUM_UPPER_RIGHT:
            v = m_corners[E_VIEW_UPPER_LEFT] / m_corners[E_VIEW_LOWER_RIGHT];
            v.Normalize();
            v = m_mLookAtPos.VectorRotate(v);
            d = v.x * m_lookPos.x + v.y * m_lookPos.y + v.z * m_lookPos.z;
            m_clipPlanes[E_CLIP_LEFT] = EVec4(v, -d);
            CalcBoxOffsets(v, m_nearOffsets[E_CLIP_LEFT], m_farOffsets[E_CLIP_LEFT]);

            m_clipPlanes[E_CLIP_BOTTOM] = EVec4(v, -d);
            CalcBoxOffsets(v, m_nearOffsets[E_CLIP_BOTTOM], m_farOffsets[E_CLIP_BOTTOM]);
            break;
        case E_FRUSTUM_LOWER_LEFT:
            v = m_corners[E_VIEW_LOWER_RIGHT] / m_corners[E_VIEW_UPPER_LEFT];
            v.Normalize();
            v = m_mLookAtPos.VectorRotate(v);
            d = v.x * m_lookPos.x + v.y * m_lookPos.y + v.z * m_lookPos.z;
            m_clipPlanes[E_CLIP_RIGHT] = EVec4(v, -d);
            CalcBoxOffsets(v, m_nearOffsets[E_CLIP_RIGHT], m_farOffsets[E_CLIP_RIGHT]);

            m_clipPlanes[E_CLIP_TOP] = EVec4(v, -d);
            CalcBoxOffsets(v, m_nearOffsets[E_CLIP_TOP], m_farOffsets[E_CLIP_TOP]);
            break;
    }
}

int E3DWindow::Test(const EBoundSphere& bs)
{
    float x = bs.vCenter.x;
    float y = bs.vCenter.y;
    float z = bs.vCenter.z;
    float rad = bs.radius;

    float d = x * m_clipPlanes[E_CLIP_LEFT].x + y * m_clipPlanes[E_CLIP_LEFT].y + z * m_clipPlanes[E_CLIP_LEFT].z +
              m_clipPlanes[E_CLIP_LEFT].w;
    if (d > rad)
    {
        return E_VIS_CULLED;
    }

    d = x * m_clipPlanes[E_CLIP_RIGHT].x + y * m_clipPlanes[E_CLIP_RIGHT].y + z * m_clipPlanes[E_CLIP_RIGHT].z +
        m_clipPlanes[E_CLIP_RIGHT].w;
    if (d > rad)
    {
        return E_VIS_CULLED;
    }

    float dScreen = x * m_clipPlanes[E_CLIP_NEAR].x + y * m_clipPlanes[E_CLIP_NEAR].y +
                    z * m_clipPlanes[E_CLIP_NEAR].z + m_clipPlanes[E_CLIP_NEAR].w;
    if (dScreen < m_nearPlane - rad)
    {
        return E_VIS_CULLED;
    }

    d = x * m_clipPlanes[E_CLIP_BOTTOM].x + y * m_clipPlanes[E_CLIP_BOTTOM].y + z * m_clipPlanes[E_CLIP_BOTTOM].z +
        m_clipPlanes[E_CLIP_BOTTOM].w;
    if (d > rad)
    {
        return E_VIS_CULLED;
    }

    d = x * m_clipPlanes[E_CLIP_TOP].x + y * m_clipPlanes[E_CLIP_TOP].y + z * m_clipPlanes[E_CLIP_TOP].z +
        m_clipPlanes[E_CLIP_TOP].w;
    if (d > rad)
    {
        return E_VIS_CULLED;
    }

    if (dScreen > m_farPlane + rad)
    {
        return E_VIS_CULLED;
    }
    return 0;
}

int E3DWindow::Test(const EBound3& box)
{
    unsigned char* boxPtr = (unsigned char*)&box;
    float x = *(float*)(boxPtr + m_nearOffsets[E_CLIP_LEFT][0]);
    float y = *(float*)(boxPtr + m_nearOffsets[E_CLIP_LEFT][1]);
    float z = *(float*)(boxPtr + m_nearOffsets[E_CLIP_LEFT][2]);
    float dNear = x * m_clipPlanes[E_CLIP_LEFT].x + y * m_clipPlanes[E_CLIP_LEFT].y + z * m_clipPlanes[E_CLIP_LEFT].z +
                  m_clipPlanes[E_CLIP_LEFT].w;
    x = *(float*)(boxPtr + m_farOffsets[E_CLIP_LEFT][0]);
    y = *(float*)(boxPtr + m_farOffsets[E_CLIP_LEFT][1]);
    z = *(float*)(boxPtr + m_farOffsets[E_CLIP_LEFT][2]);
    float dFar = x * m_clipPlanes[E_CLIP_LEFT].x + y * m_clipPlanes[E_CLIP_LEFT].y + z * m_clipPlanes[E_CLIP_LEFT].z +
                 m_clipPlanes[E_CLIP_LEFT].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return E_VIS_CULLED;
    }

    x = *(float*)(boxPtr + m_nearOffsets[E_CLIP_RIGHT][0]);
    y = *(float*)(boxPtr + m_nearOffsets[E_CLIP_RIGHT][1]);
    z = *(float*)(boxPtr + m_nearOffsets[E_CLIP_RIGHT][2]);
    dNear = x * m_clipPlanes[E_CLIP_RIGHT].x + y * m_clipPlanes[E_CLIP_RIGHT].y + z * m_clipPlanes[E_CLIP_RIGHT].z +
            m_clipPlanes[E_CLIP_RIGHT].w;
    x = *(float*)(boxPtr + m_farOffsets[E_CLIP_RIGHT][0]);
    y = *(float*)(boxPtr + m_farOffsets[E_CLIP_RIGHT][1]);
    z = *(float*)(boxPtr + m_farOffsets[E_CLIP_RIGHT][2]);
    dFar = x * m_clipPlanes[E_CLIP_RIGHT].x + y * m_clipPlanes[E_CLIP_RIGHT].y + z * m_clipPlanes[E_CLIP_RIGHT].z +
           m_clipPlanes[E_CLIP_RIGHT].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return E_VIS_CULLED;
    }

    x = *(float*)(boxPtr + m_nearOffsets[E_CLIP_NEAR][0]);
    y = *(float*)(boxPtr + m_nearOffsets[E_CLIP_NEAR][1]);
    z = *(float*)(boxPtr + m_nearOffsets[E_CLIP_NEAR][2]);
    float dScreenNear = x * m_clipPlanes[E_CLIP_NEAR].x + y * m_clipPlanes[E_CLIP_NEAR].y +
                        z * m_clipPlanes[E_CLIP_NEAR].z + m_clipPlanes[E_CLIP_NEAR].w;
    x = *(float*)(boxPtr + m_farOffsets[E_CLIP_NEAR][0]);
    y = *(float*)(boxPtr + m_farOffsets[E_CLIP_NEAR][1]);
    z = *(float*)(boxPtr + m_farOffsets[E_CLIP_NEAR][2]);
    float dScreenFar = x * m_clipPlanes[E_CLIP_NEAR].x + y * m_clipPlanes[E_CLIP_NEAR].y +
                       z * m_clipPlanes[E_CLIP_NEAR].z + m_clipPlanes[E_CLIP_NEAR].w;
    if (dScreenNear < m_nearPlane && dScreenFar < m_nearPlane)
    {
        return E_VIS_CULLED;
    }

    x = *(float*)(boxPtr + m_nearOffsets[E_CLIP_BOTTOM][0]);
    y = *(float*)(boxPtr + m_nearOffsets[E_CLIP_BOTTOM][1]);
    z = *(float*)(boxPtr + m_nearOffsets[E_CLIP_BOTTOM][2]);
    dNear = x * m_clipPlanes[E_CLIP_BOTTOM].x + y * m_clipPlanes[E_CLIP_BOTTOM].y + z * m_clipPlanes[E_CLIP_BOTTOM].z +
            m_clipPlanes[E_CLIP_BOTTOM].w;
    x = *(float*)(boxPtr + m_farOffsets[E_CLIP_BOTTOM][0]);
    y = *(float*)(boxPtr + m_farOffsets[E_CLIP_BOTTOM][1]);
    z = *(float*)(boxPtr + m_farOffsets[E_CLIP_BOTTOM][2]);
    dFar = x * m_clipPlanes[E_CLIP_BOTTOM].x + y * m_clipPlanes[E_CLIP_BOTTOM].y + z * m_clipPlanes[E_CLIP_BOTTOM].z +
           m_clipPlanes[E_CLIP_BOTTOM].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return E_VIS_CULLED;
    }

    x = *(float*)(boxPtr + m_nearOffsets[E_CLIP_TOP][0]);
    y = *(float*)(boxPtr + m_nearOffsets[E_CLIP_TOP][1]);
    z = *(float*)(boxPtr + m_nearOffsets[E_CLIP_TOP][2]);
    dNear = x * m_clipPlanes[E_CLIP_TOP].x + y * m_clipPlanes[E_CLIP_TOP].y + z * m_clipPlanes[E_CLIP_TOP].z +
            m_clipPlanes[E_CLIP_TOP].w;
    x = *(float*)(boxPtr + m_farOffsets[E_CLIP_TOP][0]);
    y = *(float*)(boxPtr + m_farOffsets[E_CLIP_TOP][1]);
    z = *(float*)(boxPtr + m_farOffsets[E_CLIP_TOP][2]);
    dFar = x * m_clipPlanes[E_CLIP_TOP].x + y * m_clipPlanes[E_CLIP_TOP].y + z * m_clipPlanes[E_CLIP_TOP].z +
           m_clipPlanes[E_CLIP_TOP].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return E_VIS_CULLED;
    }

    if (dScreenNear > m_farPlane && dScreenFar > m_farPlane)
    {
        return E_VIS_CULLED;
    }

    int flags = 0;
    if (dScreenNear <= 0.0f || dScreenFar <= 0.0f)
    {
        flags |= E_VIS_NEARCLIP;
    }
    if (dScreenNear <= m_fadePlane || dScreenFar <= m_fadePlane)
    {
        flags |= E_VIS_FADE;
    }
    return flags;
}

int E3DWindow::TestAsRect(const EBound3& box)
{
    unsigned char* boxPtr = (unsigned char*)&box;
    float x = *(float*)(boxPtr + m_nearOffsets[E_CLIP_LEFT][0]);
    float y = *(float*)(boxPtr + m_nearOffsets[E_CLIP_LEFT][1]);
    float dNear = x * m_clipPlanes[E_CLIP_LEFT].x + y * m_clipPlanes[E_CLIP_LEFT].y + m_clipPlanes[E_CLIP_LEFT].w;
    x = *(float*)(boxPtr + m_farOffsets[E_CLIP_LEFT][0]);
    y = *(float*)(boxPtr + m_farOffsets[E_CLIP_LEFT][1]);
    float dFar = x * m_clipPlanes[E_CLIP_LEFT].x + y * m_clipPlanes[E_CLIP_LEFT].y + m_clipPlanes[E_CLIP_LEFT].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return E_VIS_CULLED;
    }

    x = *(float*)(boxPtr + m_nearOffsets[E_CLIP_RIGHT][0]);
    y = *(float*)(boxPtr + m_nearOffsets[E_CLIP_RIGHT][1]);
    dNear = x * m_clipPlanes[E_CLIP_RIGHT].x + y * m_clipPlanes[E_CLIP_RIGHT].y + m_clipPlanes[E_CLIP_RIGHT].w;
    x = *(float*)(boxPtr + m_farOffsets[E_CLIP_RIGHT][0]);
    y = *(float*)(boxPtr + m_farOffsets[E_CLIP_RIGHT][1]);
    dFar = x * m_clipPlanes[E_CLIP_RIGHT].x + y * m_clipPlanes[E_CLIP_RIGHT].y + m_clipPlanes[E_CLIP_RIGHT].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return E_VIS_CULLED;
    }

    x = *(float*)(boxPtr + m_nearOffsets[E_CLIP_BOTTOM][0]);
    y = *(float*)(boxPtr + m_nearOffsets[E_CLIP_BOTTOM][1]);
    dNear = x * m_clipPlanes[E_CLIP_BOTTOM].x + y * m_clipPlanes[E_CLIP_BOTTOM].y + m_clipPlanes[E_CLIP_BOTTOM].w;
    x = *(float*)(boxPtr + m_farOffsets[E_CLIP_BOTTOM][0]);
    y = *(float*)(boxPtr + m_farOffsets[E_CLIP_BOTTOM][1]);
    dFar = x * m_clipPlanes[E_CLIP_BOTTOM].x + y * m_clipPlanes[E_CLIP_BOTTOM].y + m_clipPlanes[E_CLIP_BOTTOM].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return E_VIS_CULLED;
    }

    x = *(float*)(boxPtr + m_nearOffsets[E_CLIP_TOP][0]);
    y = *(float*)(boxPtr + m_nearOffsets[E_CLIP_TOP][1]);
    dNear = x * m_clipPlanes[E_CLIP_TOP].x + y * m_clipPlanes[E_CLIP_TOP].y + m_clipPlanes[E_CLIP_TOP].w;
    x = *(float*)(boxPtr + m_farOffsets[E_CLIP_TOP][0]);
    y = *(float*)(boxPtr + m_farOffsets[E_CLIP_TOP][1]);
    dFar = x * m_clipPlanes[E_CLIP_TOP].x + y * m_clipPlanes[E_CLIP_TOP].y + m_clipPlanes[E_CLIP_TOP].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return E_VIS_CULLED;
    }
    return 0;
}

float E3DWindow::GetFarPlaneHeight() { return 2.0f * m_farPlane / m_mProjection.d[1][1]; }

void E3DWindow::ProjectionMatrixChanged()
{
    m_mProjectionInv = m_mProjection;
    float* rows[4];
    rows[0] = m_mProjectionInv.d[0];
    rows[1] = m_mProjectionInv.d[1];
    rows[2] = m_mProjectionInv.d[2];
    rows[3] = m_mProjectionInv.d[3];
    MatrixInvert(rows, 4);
    CalcLookAtDotProjection();
}

void E3DWindow::LookAtMatrixChanged()
{
    CalcLookAtDotProjection();
    m_lookPos = m_mLookAtPos[3];
    m_lookDir = m_mLookAtPos.VectorRotate(EVec3(0.0f, 0.0f, -1.0f));
}

void E3DWindow::CalcLookAtDotProjection()
{
    m_mLookAtDotProjection.Mult4x4(m_mLookAt, m_mProjection);
    CalcViewportStructures();
}

void E3DWindow::Select(ERC* prc)
{
    EWindow::Select(prc);
    m_rViewportOut = m_rOut;
    OutputCoordinatesChanged();
    CalcViewportInput();
    prc->Viewport(&m_vpOut);
    prc->ViewMatrix(&m_mLookAt, 0, 0.0f);
    prc->ProjectionMatrix(&m_mProjection);
}

void E3DWindow::InputCoordinatesChanged() { CalcViewportInput(); }

void E3DWindow::OutputCoordinatesChanged() { CalcViewport(); }

bool E3DWindow::TransformToScreen(const EVec3& vWorld, EVec2& vScreenOut)
{
    EVec4 vEye = EVec4(vWorld) * m_mLookAtDotProjection;
    if (vEye.w > 0.0f)
    {
        float q = 1.0f / vEye.w;
        for (int i = 0; i < 2; i++)
        {
            vScreenOut[i] = vEye[i] * q * m_vpIn.vScale[i] + m_vpIn.vOffset[i];
        }
        return true;
    }
    return false;
}

bool E3DWindow::TransformToScreen(const EVec3& vWorld, EVec3& vScreenOut, float zOffset)
{
    EVec4 vEye = EVec4(vWorld) * m_mLookAtDotProjection;
    if (vEye.w > 0.0f)
    {
        float q = 1.0f / vEye.w;
        for (int i = 0; i < 2; i++)
        {
            vScreenOut[i] = vEye[i] * q * m_vpIn.vScale[i] + m_vpIn.vOffset[i];
        }

#if defined(EA_PLATFORM_REVOLUTION)
        vScreenOut.z = (vEye[2] + zOffset) * q;
#else
        vScreenOut.z = (vEye[2] + zOffset) * q * 0.5f + 0.5f;
#endif
        return true;
    }
    return false;
}

bool E3DWindow::TransformToScreen(const EVec3& vWorld, EVec4& vScreenOut)
{
    EVec4 vEye = EVec4(vWorld) * m_mLookAtDotProjection;
    if (vEye.w > 0.0f)
    {
        float q = 1.0f / vEye.w;
        for (int i = 0; i < 2; i++)
        {
            vScreenOut[i] = vEye[i] * q * m_vpIn.vScale[i] + m_vpIn.vOffset[i];
        }
        vScreenOut.z = vEye[2] * q;
        vScreenOut.w = vEye.w;
        return true;
    }
    return false;
}

void E3DWindow::TransformToScreen(const EVec3* pWorld, EVec3* pScreenOut, int nVerts)
{
    for (int i = 0; i < nVerts; i++)
    {
        EVec4 vEye = EVec4(pWorld[i]) * m_mLookAtDotProjection;
        float q = 1.0f / vEye.w;
        pScreenOut[i].x = vEye.x * q * m_vpIn.vScale.x + m_vpIn.vOffset.x;
        pScreenOut[i].y = vEye.y * q * m_vpIn.vScale.y + m_vpIn.vOffset.y;
        pScreenOut[i].z = vEye.z * q;
    }
}

bool E3DWindow::TransformToWorld(const EVec2& vScreen, EVec3& vWorldOut)
{
    EVec2 vView;
    vView.x = (vScreen[0] - m_vpIn.vOffset[0]) / m_vpIn.vScale[0];
    vView.y = (vScreen[1] - m_vpIn.vOffset[1]) / m_vpIn.vScale[1];

    if (vView.x < -1.0 || vView.x > 1.0f)
    {
        return false;
    }
    if (vView.y < -1.0 || vView.y > 1.0f)
    {
        return false;
    }

    float right;
    float bottom;
    GetFOVLengths(&right, &bottom);
    vWorldOut = m_mLookAtPos[0] * (vView[0] * right) + m_mLookAtPos[1] * (vView[1] * bottom) - m_mLookAtPos[2];
    vWorldOut.Normalize();
    return true;
}

void E3DWindow::GetFOVLengths(float* right, float* bottom)
{
    *bottom = 1.0f / m_mProjection.d[1][1];
    *right = 1.0f / m_mProjection.d[0][0];
}

void E3DWindow::SetFrustumType(int type)
{
    if (m_frustumType == type)
    {
        return;
    }
    m_frustumType = type;
    CalcViewportStructures();
}

void E3DWindow::GetCenterAtZ(float z, EVec3& out) { out = m_lookPos + ((z - m_lookPos[2]) / m_lookDir.z) * m_lookDir; }

inline void E3DWindow::GetFlatCornerAtZ(float z, EVec3& out, const EVec3& corner)
{
    EVec3 dir;
    dir = m_lookPos - corner;
    dir.z = 0.0f;
    dir.Normalize();
    out = -dir;
    out.z = z - 1.0f;
}

void E3DWindow::GetCornerAtZ(float z, EVec3& out, const EVec3& corner)
{
    EVec3 dir;
    dir = m_lookPos - corner;
    dir.Normalize();

    if (dir.z < kMinRaySlope)
    {
        dir.z = 0.0f;
        dir.Normalize();
        out = -dir;
        out.z = z - 1.0f;
    }
    else
    {
        out = m_lookPos + ((z - m_lookPos[2]) / dir.z) * dir;
        out.z = z;
    }
}

void E3DWindow::Get3DQuadFromScreenAtZ(float z, Quad* quad)
{
    EVec3 corner;
    EVec3 temp;

    EVec3 camPos = m_mLookAtPos[3];
    EVec3 camDir = m_mLookAtPos[2];
    dummyTrace("cam=");

    TransformToWorld(EVec2(1.0f, 0.0f), corner);
    corner += m_lookPos;
    GetCornerAtZ(z, temp, corner);
    dummyTrace("UR=");
    quad->SetCorner(E_QUAD_UPPER_RIGHT, temp);

    TransformToWorld(EVec2(0.0f, 0.0f), corner);
    corner += m_lookPos;
    GetCornerAtZ(z, temp, corner);
    dummyTrace("UL=");
    quad->SetCorner(E_QUAD_UPPER_LEFT, temp);

    TransformToWorld(EVec2(0.0f, 1.0f), corner);
    corner += m_lookPos;
    GetCornerAtZ(z, temp, corner);
    dummyTrace("LL=");
    quad->SetCorner(E_QUAD_LOWER_LEFT, temp);

    TransformToWorld(EVec2(1.0f, 1.0f), corner);
    corner += m_lookPos;
    GetCornerAtZ(z, temp, corner);
    dummyTrace("LR=");
    quad->SetCorner(E_QUAD_LOWER_RIGHT, temp);

    dummyTrace("quad=");
}

void E3DWindow::Get3DQuadFromScreenTrapAtZ(float z, const float* trap, Quad* quad)
{
    EVec2 screenPos;
    EA_ALIGNED(EVec3, corner, 4);
    EVec3 temp;

    dummyTrace("Cam=");

    float width = 0.5f * trap[E_TRAP_TOP_WIDTH];
    screenPos.x = 0.5f + width;
    screenPos.y = trap[E_TRAP_TOP];
    TransformToWorld(screenPos, corner);
    // POTENTIAL RETAIL BUG: ignores the result
    m_mLookAtPos.VectorRotate(corner);
    corner += m_lookPos;
    dummyTrace("UR=");
    GetFlatCornerAtZ(z, temp, corner);
    quad->SetCorner(E_QUAD_UPPER_RIGHT, temp);

    screenPos.x = 0.5f - width;
    TransformToWorld(screenPos, corner);
    m_mLookAtPos.VectorRotate(corner);
    corner += m_lookPos;
    dummyTrace("UL=");
    GetFlatCornerAtZ(z, temp, corner);
    quad->SetCorner(E_QUAD_UPPER_LEFT, temp);

    width = 0.5f * trap[E_TRAP_BOTTOM_WIDTH];
    screenPos.x = 0.5f - width;
    screenPos.y = trap[E_TRAP_BOTTOM];
    TransformToWorld(screenPos, corner);
    m_mLookAtPos.VectorRotate(corner);
    corner += m_lookPos;
    dummyTrace("LL=");
    GetCornerAtZ(z, temp, corner);
    quad->SetCorner(E_QUAD_LOWER_LEFT, temp);

    screenPos.x = 0.5f + width;
    TransformToWorld(screenPos, corner);
    m_mLookAtPos.VectorRotate(corner);
    corner += m_lookPos;
    dummyTrace("LR=");
    GetCornerAtZ(z, temp, corner);
    quad->SetCorner(E_QUAD_LOWER_RIGHT, temp);

    dummyTrace("quad=");
}
