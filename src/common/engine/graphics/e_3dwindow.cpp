#include "common/engine/graphics/e_3dwindow.h"
#include <EABase/eabase.h>
#include "common/engine/graphics/e_texture.h"
#include "common/engine/graphics/e_dl.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/base/core/e_math.h"
#include "common/base/core/e_boundsphere.h"
#include "common/engine/utility/quad.h"

E3DWindow::E3DWindow()
{
    m_mProjection.Id();
    m_mLookAt.Id();
    m_mLookAtDotProjection.Id();
    m_frustumType = 1;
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
    m_fadePlane = 3.2f;
    if (nearPlane < 3.2f)
    {
        m_fadePlane = nearPlane;
    }
    m_farPlane = farPlane;
    m_mProjection = mProj;
    ProjectionMatrixChanged();
}

static inline EMat4 MatMult(const EMat4& a, const EMat4& b)
{
    EMat4 r;
    r.Mult4x4(a, b);
    return r;
}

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
    mat = mat2.Scale(EVec3(scale_x, scale_y, scale_z));
    mProj = MatMult(mat, mProj);
    mat = mat2.Scale(EVec3(scale_x_correction, scale_y_correction, 1.0f));
    mProj = MatMult(mProj, mat);
    m_fovY = 0.0f;
    m_aspectRatio = (right - left) / (bottom - top);
    m_nearPlane = nearPlane;
    m_fadePlane = nearPlane;
    m_farPlane = farPlane;
    m_mProjection = mProj;
    ProjectionMatrixChanged();
    m_mProjectionNormalized = m_mProjection;
    m_mProjectionNormalized._00 *= 0.5f;
    m_mProjectionNormalized._01 *= 0.5f;
    m_mProjectionNormalized._02 *= 0.5f;
    m_mProjectionNormalized._03 *= 0.5f;
    m_mProjectionNormalized._10 *= -0.5f;
    m_mProjectionNormalized._11 *= -0.5f;
    m_mProjectionNormalized._12 *= -0.5f;
    m_mProjectionNormalized._13 *= -0.5f;
    m_mProjectionNormalized._30 *= 0.5f;
    m_mProjectionNormalized._30 += 0.5f;
    m_mProjectionNormalized._31 *= -0.5f;
    m_mProjectionNormalized._31 += 0.5f;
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
    m_mProjectionNormalized = m_mProjection;
    m_mProjectionNormalized._00 *= 0.5f;
    m_mProjectionNormalized._01 *= 0.5f;
    m_mProjectionNormalized._02 *= 0.5f;
    m_mProjectionNormalized._03 *= 0.5f;
    m_mProjectionNormalized._10 *= -0.5f;
    m_mProjectionNormalized._11 *= -0.5f;
    m_mProjectionNormalized._12 *= -0.5f;
    m_mProjectionNormalized._13 *= -0.5f;
    m_mProjectionNormalized._30 *= 0.5f;
    m_mProjectionNormalized._30 += 0.5f;
    m_mProjectionNormalized._31 *= -0.5f;
    m_mProjectionNormalized._31 += 0.5f;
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
    EA_ALIGNED(EVec3, v, 4);
    float d;

    vcam = EVec4(scale.x * (m_rClipIn.left - off.x), scale.y * (m_rClipIn.top - off.y), scale.z * (z - off.z), 1.0f);
    m_corners[0] = vcam * m_mProjectionInv;
    vcam = EVec4(scale.x * (m_rClipIn.right - off.x), scale.y * (m_rClipIn.top - off.y), scale.z * (z - off.z), 1.0f);
    m_corners[1] = vcam * m_mProjectionInv;
    vcam = EVec4(scale.x * (m_rClipIn.left - off.x), scale.y * (m_rClipIn.bottom - off.y), scale.z * (z - off.z), 1.0f);
    m_corners[2] = vcam * m_mProjectionInv;
    vcam =
        EVec4(scale.x * (m_rClipIn.right - off.x), scale.y * (m_rClipIn.bottom - off.y), scale.z * (z - off.z), 1.0f);
    m_corners[3] = vcam * m_mProjectionInv;

    if (m_frustumType != 2)
    {
        v = m_corners[0] / m_corners[2];
        v = v.Normalize();
        v = m_mLookAtPos.VectorRotate(v);
        d = v.x * m_lookPos.x + v.y * m_lookPos.y + v.z * m_lookPos.z;
        m_clipPlanes[0] = EVec4(v, -d);
        CalcBoxOffsets(v, m_nearOffsets[0], m_farOffsets[0]);

        v = m_corners[2] / m_corners[3];
        v = v.Normalize();
        v = m_mLookAtPos.VectorRotate(v);
        d = v.x * m_lookPos.x + v.y * m_lookPos.y + v.z * m_lookPos.z;
        m_clipPlanes[3] = EVec4(v, -d);
        CalcBoxOffsets(v, m_nearOffsets[3], m_farOffsets[3]);
    }
    if (m_frustumType != 3)
    {
        v = m_corners[3] / m_corners[1];
        v = v.Normalize();
        v = m_mLookAtPos.VectorRotate(v);
        d = v.x * m_lookPos.x + v.y * m_lookPos.y + v.z * m_lookPos.z;
        m_clipPlanes[1] = EVec4(v, -d);
        CalcBoxOffsets(v, m_nearOffsets[1], m_farOffsets[1]);

        v = m_corners[1] / m_corners[0];
        v = v.Normalize();
        v = m_mLookAtPos.VectorRotate(v);
        d = v.x * m_lookPos.x + v.y * m_lookPos.y + v.z * m_lookPos.z;
        m_clipPlanes[2] = EVec4(v, -d);
        CalcBoxOffsets(v, m_nearOffsets[2], m_farOffsets[2]);
    }

    v = m_mLookAtPos.VectorRotate(EVec3(0.0f, 0.0f, -1.0f));
    d = v.x * m_lookPos.x + v.y * m_lookPos.y + v.z * m_lookPos.z;
    m_clipPlanes[4] = EVec4(v, -d);
    CalcBoxOffsets(v, m_nearOffsets[4], m_farOffsets[4]);

    switch (m_frustumType)
    {
        case 1:
            break;
        case 2:
            v = m_corners[0] / m_corners[3];
            v.Normalize();
            v = m_mLookAtPos.VectorRotate(v);
            d = v.x * m_lookPos.x + v.y * m_lookPos.y + v.z * m_lookPos.z;
            m_clipPlanes[0] = EVec4(v, -d);
            CalcBoxOffsets(v, m_nearOffsets[0], m_farOffsets[0]);

            m_clipPlanes[3] = EVec4(v, -d);
            CalcBoxOffsets(v, m_nearOffsets[3], m_farOffsets[3]);
            break;
        case 3:
            v = m_corners[3] / m_corners[0];
            v.Normalize();
            v = m_mLookAtPos.VectorRotate(v);
            d = v.x * m_lookPos.x + v.y * m_lookPos.y + v.z * m_lookPos.z;
            m_clipPlanes[1] = EVec4(v, -d);
            CalcBoxOffsets(v, m_nearOffsets[1], m_farOffsets[1]);

            m_clipPlanes[2] = EVec4(v, -d);
            CalcBoxOffsets(v, m_nearOffsets[2], m_farOffsets[2]);
            break;
    }
}

int E3DWindow::Test(const EBoundSphere& bs)
{
    float x = bs.vCenter.x;
    float y = bs.vCenter.y;
    float z = bs.vCenter.z;
    float rad = bs.radius;
    float d = x * m_clipPlanes[0].x + y * m_clipPlanes[0].y + z * m_clipPlanes[0].z + m_clipPlanes[0].w;
    if (d > rad)
    {
        return E_VIS_CULLED;
    }
    d = x * m_clipPlanes[1].x + y * m_clipPlanes[1].y + z * m_clipPlanes[1].z + m_clipPlanes[1].w;
    if (d > rad)
    {
        return E_VIS_CULLED;
    }
    float dScreen = x * m_clipPlanes[4].x + y * m_clipPlanes[4].y + z * m_clipPlanes[4].z + m_clipPlanes[4].w;
    if (dScreen < m_nearPlane - rad)
    {
        return E_VIS_CULLED;
    }
    d = x * m_clipPlanes[3].x + y * m_clipPlanes[3].y + z * m_clipPlanes[3].z + m_clipPlanes[3].w;
    if (d > rad)
    {
        return E_VIS_CULLED;
    }
    d = x * m_clipPlanes[2].x + y * m_clipPlanes[2].y + z * m_clipPlanes[2].z + m_clipPlanes[2].w;
    if (d > rad)
    {
        return E_VIS_CULLED;
    }
    return dScreen > m_farPlane + rad;
}

int E3DWindow::Test(const EBound3& box)
{
    unsigned char* boxPtr = (unsigned char*)&box;
    float x = *(float*)(boxPtr + m_nearOffsets[0][0]);
    float y = *(float*)(boxPtr + m_nearOffsets[0][1]);
    float z = *(float*)(boxPtr + m_nearOffsets[0][2]);
    float dNear = x * m_clipPlanes[0].x + y * m_clipPlanes[0].y + z * m_clipPlanes[0].z + m_clipPlanes[0].w;
    x = *(float*)(boxPtr + m_farOffsets[0][0]);
    y = *(float*)(boxPtr + m_farOffsets[0][1]);
    z = *(float*)(boxPtr + m_farOffsets[0][2]);
    float dFar = x * m_clipPlanes[0].x + y * m_clipPlanes[0].y + z * m_clipPlanes[0].z + m_clipPlanes[0].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return E_VIS_CULLED;
    }
    x = *(float*)(boxPtr + m_nearOffsets[1][0]);
    y = *(float*)(boxPtr + m_nearOffsets[1][1]);
    z = *(float*)(boxPtr + m_nearOffsets[1][2]);
    dNear = x * m_clipPlanes[1].x + y * m_clipPlanes[1].y + z * m_clipPlanes[1].z + m_clipPlanes[1].w;
    x = *(float*)(boxPtr + m_farOffsets[1][0]);
    y = *(float*)(boxPtr + m_farOffsets[1][1]);
    z = *(float*)(boxPtr + m_farOffsets[1][2]);
    dFar = x * m_clipPlanes[1].x + y * m_clipPlanes[1].y + z * m_clipPlanes[1].z + m_clipPlanes[1].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return E_VIS_CULLED;
    }
    x = *(float*)(boxPtr + m_nearOffsets[4][0]);
    y = *(float*)(boxPtr + m_nearOffsets[4][1]);
    z = *(float*)(boxPtr + m_nearOffsets[4][2]);
    float dScreenNear = x * m_clipPlanes[4].x + y * m_clipPlanes[4].y + z * m_clipPlanes[4].z + m_clipPlanes[4].w;
    x = *(float*)(boxPtr + m_farOffsets[4][0]);
    y = *(float*)(boxPtr + m_farOffsets[4][1]);
    z = *(float*)(boxPtr + m_farOffsets[4][2]);
    float dScreenFar = x * m_clipPlanes[4].x + y * m_clipPlanes[4].y + z * m_clipPlanes[4].z + m_clipPlanes[4].w;
    if (dScreenNear < m_nearPlane && dScreenFar < m_nearPlane)
    {
        return E_VIS_CULLED;
    }
    x = *(float*)(boxPtr + m_nearOffsets[3][0]);
    y = *(float*)(boxPtr + m_nearOffsets[3][1]);
    z = *(float*)(boxPtr + m_nearOffsets[3][2]);
    dNear = x * m_clipPlanes[3].x + y * m_clipPlanes[3].y + z * m_clipPlanes[3].z + m_clipPlanes[3].w;
    x = *(float*)(boxPtr + m_farOffsets[3][0]);
    y = *(float*)(boxPtr + m_farOffsets[3][1]);
    z = *(float*)(boxPtr + m_farOffsets[3][2]);
    dFar = x * m_clipPlanes[3].x + y * m_clipPlanes[3].y + z * m_clipPlanes[3].z + m_clipPlanes[3].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return E_VIS_CULLED;
    }
    x = *(float*)(boxPtr + m_nearOffsets[2][0]);
    y = *(float*)(boxPtr + m_nearOffsets[2][1]);
    z = *(float*)(boxPtr + m_nearOffsets[2][2]);
    dNear = x * m_clipPlanes[2].x + y * m_clipPlanes[2].y + z * m_clipPlanes[2].z + m_clipPlanes[2].w;
    x = *(float*)(boxPtr + m_farOffsets[2][0]);
    y = *(float*)(boxPtr + m_farOffsets[2][1]);
    z = *(float*)(boxPtr + m_farOffsets[2][2]);
    dFar = x * m_clipPlanes[2].x + y * m_clipPlanes[2].y + z * m_clipPlanes[2].z + m_clipPlanes[2].w;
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
    float x = *(float*)(boxPtr + m_nearOffsets[0][0]);
    float y = *(float*)(boxPtr + m_nearOffsets[0][1]);
    float dNear = x * m_clipPlanes[0].x + y * m_clipPlanes[0].y + m_clipPlanes[0].w;
    x = *(float*)(boxPtr + m_farOffsets[0][0]);
    y = *(float*)(boxPtr + m_farOffsets[0][1]);
    float dFar = x * m_clipPlanes[0].x + y * m_clipPlanes[0].y + m_clipPlanes[0].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return 1;
    }
    x = *(float*)(boxPtr + m_nearOffsets[1][0]);
    y = *(float*)(boxPtr + m_nearOffsets[1][1]);
    dNear = x * m_clipPlanes[1].x + y * m_clipPlanes[1].y + m_clipPlanes[1].w;
    x = *(float*)(boxPtr + m_farOffsets[1][0]);
    y = *(float*)(boxPtr + m_farOffsets[1][1]);
    dFar = x * m_clipPlanes[1].x + y * m_clipPlanes[1].y + m_clipPlanes[1].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return 1;
    }
    x = *(float*)(boxPtr + m_nearOffsets[3][0]);
    y = *(float*)(boxPtr + m_nearOffsets[3][1]);
    dNear = x * m_clipPlanes[3].x + y * m_clipPlanes[3].y + m_clipPlanes[3].w;
    x = *(float*)(boxPtr + m_farOffsets[3][0]);
    y = *(float*)(boxPtr + m_farOffsets[3][1]);
    dFar = x * m_clipPlanes[3].x + y * m_clipPlanes[3].y + m_clipPlanes[3].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return 1;
    }
    x = *(float*)(boxPtr + m_nearOffsets[2][0]);
    y = *(float*)(boxPtr + m_nearOffsets[2][1]);
    dNear = x * m_clipPlanes[2].x + y * m_clipPlanes[2].y + m_clipPlanes[2].w;
    x = *(float*)(boxPtr + m_farOffsets[2][0]);
    y = *(float*)(boxPtr + m_farOffsets[2][1]);
    dFar = x * m_clipPlanes[2].x + y * m_clipPlanes[2].y + m_clipPlanes[2].w;
    if (dNear > 0.0f && dFar > 0.0f)
    {
        return 1;
    }
    return 0;
}

float E3DWindow::GetViewHeight() { return 2.0f / m_mProjection.d[1][1]; }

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
    OutToIn(m_rViewportOut.left, m_rViewportOut.top, m_rViewportIn.left, m_rViewportIn.top);
    OutToIn(m_rViewportOut.right, m_rViewportOut.bottom, m_rViewportIn.right, m_rViewportIn.bottom);
    CalcViewportStructures();
    prc->Viewport(&m_vpOut);
    prc->ViewMatrix(&m_mLookAt, 0, 0.0f);
    prc->ProjectionMatrix(&m_mProjection);
}

void E3DWindow::InputCoordinatesChanged()
{
    OutToIn(m_rViewportOut.left, m_rViewportOut.top, m_rViewportIn.left, m_rViewportIn.top);
    OutToIn(m_rViewportOut.right, m_rViewportOut.bottom, m_rViewportIn.right, m_rViewportIn.bottom);
    CalcViewportStructures();
}

void E3DWindow::OutputCoordinatesChanged()
{
    InToOut(m_rViewportIn.left, m_rViewportIn.top, m_rViewportOut.left, m_rViewportOut.top);
    InToOut(m_rViewportIn.right, m_rViewportIn.bottom, m_rViewportOut.right, m_rViewportOut.bottom);
    CalcViewportStructures();
}

bool E3DWindow::TransformToScreen(const EVec3& vWorld, EVec2& vScreenOut)
{
    EVec4 vEye = EVec4(vWorld) * m_mLookAtDotProjection;
    if (vEye.w > 0.0f)
    {
        float q = 1.0f / vEye.w;
        vScreenOut.x = m_vpIn.vOffset[0] + q * vEye.x * m_vpIn.vScale[0];
        vScreenOut.y = m_vpIn.vOffset[1] + q * vEye.y * m_vpIn.vScale[1];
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
        vScreenOut.x = m_vpIn.vOffset[0] + q * vEye.x * m_vpIn.vScale[0];
        vScreenOut.y = m_vpIn.vOffset[1] + q * vEye.y * m_vpIn.vScale[1];
        float z = zOffset + vEye.z;
        vScreenOut.z = q * z;
        return true;
    }
    return false;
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
    vWorldOut = m_mLookAtPos[0] * (right * vView.x) + m_mLookAtPos[1] * (bottom * vView.y) - m_mLookAtPos[2];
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
    if (m_frustumType != type)
    {
        m_frustumType = type;
        CalcViewportStructures();
    }
}

void dummyTrace(const char*, ...) {}

static inline void FlatCorner(EVec3& out, const EVec3& eye, const EVec3& pos, float z)
{
    EVec3 dir;
    dir = eye - pos;
    dir.z = 0.0f;
    dir.Normalize();
    out = -dir;
    out.z = z - 1.0f;
}

static inline void CornerAtZ(EVec3& out, EVec3& eye, const EVec3& pos, float z)
{
    EVec3 dir;
    dir = eye - pos;
    dir.Normalize();
    if (dir.z < 0.1736f)
    {
        dir.z = 0.0f;
        dir.Normalize();
        out = -dir;
        out.z = z - 1.0f;
    }
    else
    {
        out = eye + ((z - eye[2]) / dir.z) * dir;
        out.z = z;
    }
}

void E3DWindow::Get3DQuadFromScreenAtZ(float z, Quad* quad)
{
    EVec3 corner;
    EVec3 temp;

    TransformToWorld(EVec2(1.0f, 0.0f), corner);
    corner += m_lookPos;
    CornerAtZ(temp, m_lookPos, corner, z);
    dummyTrace("UR=");
    quad->SetCorner(0, temp);

    TransformToWorld(EVec2(0.0f, 0.0f), corner);
    corner += m_lookPos;
    CornerAtZ(temp, m_lookPos, corner, z);
    dummyTrace("UL=");
    quad->SetCorner(1, temp);

    TransformToWorld(EVec2(0.0f, 1.0f), corner);
    corner += m_lookPos;
    CornerAtZ(temp, m_lookPos, corner, z);
    dummyTrace("LL=");
    quad->SetCorner(2, temp);

    TransformToWorld(EVec2(1.0f, 1.0f), corner);
    corner += m_lookPos;
    CornerAtZ(temp, m_lookPos, corner, z);
    dummyTrace("LR=");
    quad->SetCorner(3, temp);

    dummyTrace("quad=");
}

void E3DWindow::Get3DQuadFromScreenTrapAtZ(float z, const float* trap, Quad* quad)
{
    EVec2 screenPos;
    EA_ALIGNED(EVec3, corner, 4);
    EVec3 temp;

    dummyTrace("Cam=");

    float width = 0.5f * trap[1];
    screenPos.x = 0.5f + width;
    screenPos.y = trap[0];
    TransformToWorld(screenPos, corner);
    m_mLookAtPos.VectorRotate(corner);
    corner += m_lookPos;
    dummyTrace("UR=");
    FlatCorner(temp, m_lookPos, corner, z);
    quad->SetCorner(0, temp);

    screenPos.x = 0.5f - width;
    TransformToWorld(screenPos, corner);
    m_mLookAtPos.VectorRotate(corner);
    corner += m_lookPos;
    dummyTrace("UL=");
    FlatCorner(temp, m_lookPos, corner, z);
    quad->SetCorner(1, temp);

    width = 0.5f * trap[3];
    screenPos.x = 0.5f - width;
    screenPos.y = trap[2];
    TransformToWorld(screenPos, corner);
    m_mLookAtPos.VectorRotate(corner);
    corner += m_lookPos;
    dummyTrace("LL=");
    CornerAtZ(temp, m_lookPos, corner, z);
    quad->SetCorner(2, temp);

    screenPos.x = 0.5f + width;
    TransformToWorld(screenPos, corner);
    m_mLookAtPos.VectorRotate(corner);
    corner += m_lookPos;
    dummyTrace("LR=");
    CornerAtZ(temp, m_lookPos, corner, z);
    quad->SetCorner(3, temp);

    dummyTrace("quad=");
}
