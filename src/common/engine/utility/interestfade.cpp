#include "common/engine/utility/interestfade.h"
#include <EABase/eabase.h>
#include "target/game/level/e_instance.h"

char _profStatPrintBuff[32];
TrapezoidFade _interestFade;
PyramidFade g_pyramidFade;
LineFade g_lineFade;
HeightFade g_heightFade;

static inline float PlaneFromPoints(EVec4& plane, const EVec3& o, const EVec3& p1, const EVec3& p2)
{
    (EVec3&)plane = (o - p1) / (o - p2);
    plane.Normalize3();
    return p1 * *(EVec3*)&plane;
}

void TrapezoidFade::Setup()
{
    EVec3 vDelta;
    float fD;
    EVec3 vEyetoInterestPerp;
    EVec3 vNear;
    EVec3 vFar;
    EVec3 vInterest;
    if (!m_parmsChanged)
    {
        return;
    }

    m_trapNearCenterPos = m_eye;
    if (!m_bIn3D)
    {
        m_trapNearCenterPos.z = 0.0f;
    }

    vDelta = m_interest - m_eye;
    vDelta.Normalize();
    vInterest = m_interest + vDelta * 0.5f;
    vDelta = vInterest - m_eye;
    if (!m_bIn3D)
    {
        vDelta.z = 0.0f;
    }

    m_trapWall[kTrapWallFar].Set(vDelta.x, vDelta.y, vDelta.z, 1.0f);
    float mag = m_trapWall[kTrapWallFar].Mag();
    m_trapBounds.vMax.x =
        m_fadeDistNearSideOfFadeLine +
        (m_fadeRange + 0.5f * (m_trapWidthAtEye > m_trapWidthAtInterest ? m_trapWidthAtEye : m_trapWidthAtInterest));
    m_trapBounds.vMin.x = -m_trapBounds.vMax.x;
    m_trapBounds.vMin.y = 0.0f;
    m_trapBounds.vMax.y = m_fadeDistNearSideOfFadeLine + (mag + m_fadeRange);
    m_trapBounds.vMax.z = 0.0f;
    m_trapBounds.vMin.z = 0.0f;

    if (!m_bIn3D)
    {
        ((EVec2&)m_trapWall[kTrapWallFar]).Normalize();
        m_trapWall[kTrapWallFar].z = 0.0f;
        m_trapWall[kTrapWallFar].w = -mag;
        vDelta = m_trapWall[kTrapWallFar];
        vEyetoInterestPerp.Set(vDelta.y, -vDelta.x, 0.0f);

        vNear = m_eye - (0.5f * m_trapWidthAtEye) * vEyetoInterestPerp;
        vFar = vInterest - (0.5f * m_trapWidthAtInterest) * vEyetoInterestPerp;
        vDelta = vNear - vFar;
        fD = -vDelta.x;
        vDelta.x = vDelta.y;
        vDelta.y = fD;
        vDelta.z = 0.0f;
        m_trapWall[kTrapWallLeft].Set(vDelta.x, vDelta.y, vDelta.z, 1.0f);
        ((EVec2&)m_trapWall[kTrapWallLeft]).Normalize();
        m_trapWall[kTrapWallLeft].z = 0.0f;
        m_trapWall[kTrapWallLeft].w = 1.0f;
        vDelta = vNear - m_eye;
        fD = vDelta * *(EVec3*)&m_trapWall[kTrapWallLeft];
        m_trapWall[kTrapWallLeft].w = -fD;

        vNear = m_eye + (0.5f * m_trapWidthAtEye) * vEyetoInterestPerp;
        vFar = vInterest + (0.5f * m_trapWidthAtInterest) * vEyetoInterestPerp;
        vDelta = vFar - vNear;
        vDelta.Set(vDelta.y, -vDelta.x, 0.0f);
        m_trapWall[kTrapWallRight].Set(vDelta.x, vDelta.y, vDelta.z, 1.0f);
        ((EVec2&)m_trapWall[kTrapWallRight]).Normalize();
        m_trapWall[kTrapWallRight].z = 0.0f;
        m_trapWall[kTrapWallRight].w = 1.0f;
        vDelta = vNear - m_eye;
        fD = vDelta * *(EVec3*)&m_trapWall[kTrapWallRight];
        m_trapWall[kTrapWallRight].w = -fD;
    }
    else
    {
        m_trapWall[kTrapWallFar].Normalize3();
        fD = -(vInterest * *(EVec3*)&m_trapWall[kTrapWallFar]);
        m_trapWall[kTrapWallFar].w = fD;
        vDelta = *(EVec3*)&m_trapWall[kTrapWallFar];
        vEyetoInterestPerp.Set(vDelta.y, -vDelta.x, 0.0f);

        vNear = m_eye - (0.5f * m_trapWidthAtEye) * vEyetoInterestPerp;
        vFar = vInterest - (0.5f * m_trapWidthAtInterest) * vEyetoInterestPerp;
        EA_ALIGNED(EVec3, v3, 4) = vNear + m_up * 5.0f;
        fD = PlaneFromPoints(m_trapWall[kTrapWallLeft], vFar, vNear, v3);
        m_trapWall[kTrapWallLeft].w = -fD;

        vNear = m_eye + (0.5f * m_trapWidthAtEye) * vEyetoInterestPerp;
        vFar = vInterest + (0.5f * m_trapWidthAtInterest) * vEyetoInterestPerp;
        v3 = vNear + m_up * 5.0f;
        fD = PlaneFromPoints(m_trapWall[kTrapWallRight], vNear, vFar, v3);
        m_trapWall[kTrapWallRight].w = -fD;

        if (m_planeCount > kTrapWallUnknown3)
        {
            vNear = m_eye - (0.5f * m_trapWidthAtEye) * vEyetoInterestPerp;
            vFar = vInterest - (0.5f * m_trapWidthAtInterest) * vEyetoInterestPerp;
            vDelta = vNear - vFar;
            vDelta.Set(0.0f, vDelta.z, -vDelta.x);
            m_trapWall[kTrapWallUnknown3].Set(vDelta.x, vDelta.y, vDelta.z, 1.0f);
            m_trapWall[kTrapWallUnknown3].Normalize3();
            vDelta = vNear - m_eye;
            fD = vDelta * *(EVec3*)&m_trapWall[kTrapWallUnknown3];
            m_trapWall[kTrapWallUnknown3].w = -fD;

            vNear = m_eye + (0.5f * m_trapWidthAtEye) * vEyetoInterestPerp;
            vFar = vInterest + (0.5f * m_trapWidthAtInterest) * vEyetoInterestPerp;
            vDelta = vFar - vNear;
            vDelta.Set(0.0f, vDelta.z, -vDelta.x);
            m_trapWall[kTrapWallUnknown4].Set(vDelta.x, vDelta.y, vDelta.z, 1.0f);
            m_trapWall[kTrapWallUnknown4].Normalize3();
            vDelta = vNear - m_eye;
            fD = vDelta * *(EVec3*)&m_trapWall[kTrapWallUnknown4];
            m_trapWall[kTrapWallUnknown4].w = -fD;
        }
    }

    m_parmsChanged = false;
}

float TrapezoidFade::CalcAlpha(const EBound3& bounds)
{
    if (!m_bEnabled)
    {
        return 1.0f;
    }
    if (m_parmsChanged)
    {
        Setup();
    }

    EVec3 pt = (bounds.vMin + bounds.vMax) * 0.5f;
    if (!m_bIn3D)
    {
        pt.z = 0.0f;
    }
    if (!m_bIn3D)
    {
        pt = pt - m_trapNearCenterPos;
    }

    float fdMax = -100.0f;
    for (int i = 0; i < m_planeCount; i++)
    {
        float d = pt * (EVec3&)m_trapWall[i];
        d += m_trapWall[i].w;
        d -= m_fadeDistNearSideOfFadeLine;
        if (d > fdMax)
        {
            fdMax = d;
        }
    }

    float retAlpha = fdMax * m_fadeRecipricalRange;
    if (retAlpha >= m_fadeMaxAlpha)
    {
        retAlpha = 1.0f;
    }
    else if (retAlpha < m_fadeMinAlpha)
    {
        retAlpha = m_fadeLowAlpha;
    }
    return retAlpha;
}

PyramidFade::PyramidFade()
{
    m_planeRight.Clear();
    m_planeLeft.Clear();
    m_planeFar.Clear();
    m_planeBottom.Clear();
    m_planeTop.Clear();
    m_CameraPos = EVec3(0.0f);
    m_SimPos = EVec3(0.0f);
    m_isEnabled = true;
    m_isPointTest = true;
    m_isInstantFade = false;
    m_excludeFromFade[0] = NULL;
    m_excludeFromFade[1] = NULL;
}

void PyramidFade::Setup(const EVec3& eye, const EVec3* farPlaneCorners)
{
    EVec3 a = farPlaneCorners[1] - eye;
    EVec3 b = farPlaneCorners[2] - eye;
    m_CameraPos = eye;

    EVec3 nRight = a / b;
    nRight.Normalize();
    m_planeRight.SetPlane(EVec4(nRight.x, nRight.y, nRight.z, -eye * nRight));

    EVec3 nTop = nRight / b;
    nTop.Normalize();
    m_planeTop.SetPlane(EVec4(nTop.x, nTop.y, nTop.z, -eye * nTop));

    EVec3 c = farPlaneCorners[3] - eye;
    EVec3 nLeft = nTop / c;
    nLeft.Normalize();
    m_planeLeft.SetPlane(EVec4(nLeft.x, nLeft.y, nLeft.z, -eye * nLeft));

    EVec3 d = a - b;
    EVec3 nFar = nRight / d;
    nFar.Normalize();
    m_planeFar.SetPlane(EVec4(nFar.x, nFar.y, nFar.z, -farPlaneCorners[1] * nFar));

    EVec3 nBottom = a / nRight;
    nBottom.Normalize();
    m_planeBottom.SetPlane(EVec4(nBottom.x, nBottom.y, nBottom.z, -eye * nBottom));

    m_farCenter.x = 0.5f * (farPlaneCorners[0][0] + farPlaneCorners[1][0]);
    m_farCenter.y = 0.5f * (farPlaneCorners[0][1] + farPlaneCorners[1][1]);
    DeriveDepthData();
}

void PyramidFade::DeriveDepthData()
{
    EBound3 box;
    float* boxAddr = (float*)&box;
    EVec4 planeEq = m_planeFar.GetPlane();

    for (int i = 0; i < 2; i++)
    {
        if (planeEq[i] > 0.0f)
        {
            m_depthNegVertex[i] = &box.vMin.d[i] - boxAddr;
            m_depthSign[i] = 1.0f;
        }
        else
        {
            m_depthNegVertex[i] = &box.vMax.d[i] - boxAddr;
            m_depthSign[i] = -1.0f;
        }
        m_depth[i] = -m_depthSign[i] * m_farCenter[i];
    }

    if (!m_isEnabled)
    {
        m_depth.x = 1.0f;
        m_depthSign.x = 0.0f;
    }
}

bool PyramidFade::IsOutsideFadeVolume(EInstance* instance, const EBound3& bounds) const
{
    float distCamSim;
    float distCamCenter;

    if (m_interestFade == kInterestFade_NoObjects)
    {
        return true;
    }

    void* obj = instance;
    if (m_interestFade == kInterestFade_NonInteractableObjects && instance != NULL && obj != (void*)kMidLotInstance &&
        instance->HasInteractions())
    {
        return true;
    }
    if (m_planeLeft.IsBoxOutside((const float*)&bounds) || m_planeRight.IsBoxOutside((const float*)&bounds))
    {
        return true;
    }

    if (m_isPointTest)
    {
        bool test1 = ((const float*)&bounds)[m_depthNegVertex[0]] * m_depthSign[0] + m_depth[0] > 0.0f;
        bool test2 = ((const float*)&bounds)[m_depthNegVertex[1]] * m_depthSign[1] + m_depth[1] > 0.0f;
        bool test3 = m_planeBottom.IsBoxOutside((const float*)&bounds);
        bool test4 = m_planeTop.IsBoxOutside((const float*)&bounds);
        bool test5 = false;
        bool test6 = instance == m_excludeFromFade[0];
        bool test7 = instance == m_excludeFromFade[1];
        distCamSim = (m_SimPos - m_CameraPos).Mag();
        distCamCenter = (m_CameraPos - bounds.Center()).Mag();
        float kFudgeFac = 1.1f;
        bool test8 = kFudgeFac * distCamSim < distCamCenter;

        return test1 || test2 || test3 || test4 || test5 || test6 || test7 || test8;
    }

    return m_planeFar.IsBoxOutside((const float*)&bounds) || m_planeBottom.IsBoxOutside((const float*)&bounds) ||
           m_planeTop.IsBoxOutside((const float*)&bounds) || instance == m_excludeFromFade[0] ||
           instance == m_excludeFromFade[1];
}

void PyramidFade::SetEnabled(bool b)
{
    if (b != m_isEnabled)
    {
        m_isEnabled = b;
        DeriveDepthData();
    }
}

static const float kMaxReciprocal = 10000.0f;

void LineFade::Setup(const EVec3& eye, const EVec3& interest)
{
    float inv;
    m_eyePoint = eye;
    m_interestPoint = interest;
    m_interestTestPoint = interest;
    m_eye2Interest = interest - eye;

    for (int i = 0; i < 3; i++)
    {
        if (fabsf(m_eye2Interest[i]) > 5.0e-6f)
        {
            inv = 1.0f / m_eye2Interest[i];
        }
        else
        {
            inv = kMaxReciprocal;
        }
        m_eye2InterestRecip[i] = inv;
    }

    if (!m_isEnabled)
    {
        m_eye2InterestRecip.x = kMaxReciprocal;
        m_eye2InterestRecip.y = kMaxReciprocal;
        m_eye2InterestRecip.z = kMaxReciprocal;
        m_interestTestPoint.x = -10000.0f;
        m_interestTestPoint.y = -10000.0f;
    }
}

bool LineFade::IsLineIntersected(const EBound3& bounds) const
{
    for (int d = 0; d < 3; d++)
    {
        int dp1 = (d + 1) % 3;
        int dp2 = (d + 2) % 3;
        float invDelta = m_eye2InterestRecip[d];

        if (invDelta > 0.0f)
        {
            float tmin = (bounds.vMin[d] - m_eyePoint[d]) * invDelta;
            if (tmin >= 0.0f && tmin <= 1.0f)
            {
                float imindp1 = m_eyePoint[dp1] + tmin * m_eye2Interest[dp1];
                float imindp2 = m_eyePoint[dp2] + tmin * m_eye2Interest[dp2];
                if (imindp1 >= bounds.vMin[dp1] && imindp1 <= bounds.vMax[dp1] && imindp2 >= bounds.vMin[dp2] &&
                    imindp2 <= bounds.vMax[dp2])
                {
                    return true;
                }
            }
        }
        else
        {
            float tmax = (bounds.vMax[d] - m_eyePoint[d]) * invDelta;
            if (tmax >= 0.0f && tmax <= 1.0f)
            {
                float imaxdp1 = m_eyePoint[dp1] + tmax * m_eye2Interest[dp1];
                float imaxdp2 = m_eyePoint[dp2] + tmax * m_eye2Interest[dp2];
                if (imaxdp1 >= bounds.vMin[dp1] && imaxdp1 <= bounds.vMax[dp1] && imaxdp2 >= bounds.vMin[dp2] &&
                    imaxdp2 <= bounds.vMax[dp2])
                {
                    return true;
                }
            }
        }
    }
    return false;
}

void LineFade::SetEnabled(bool b)
{
    if (m_isEnabled != b)
    {
        m_isEnabled = b;
        Setup(m_eyePoint, m_interestPoint);
    }
}

static const float kCeilingFadeStartHeight = 2.5f;

void HeightFade::Setup(const EVec3& eye)
{
    m_viewHeight = eye.z;
    m_ceilingAlpha = 0.0f;
    if (m_viewHeight < kCeilingFadeStartHeight)
    {
        m_ceilingAlpha = 1.0f;
    }
    else if (m_viewHeight < 3.0)
    {
        m_ceilingAlpha = 1.0f - (m_viewHeight - kCeilingFadeStartHeight) / 0.5f;
    }
}

EVec3 HeightFade::GenerateAdjustedInterestPt(const EVec3& baseEyePoint, EVec3 baseInterestPoint)
{
    EVec3 delta = baseInterestPoint - baseEyePoint;
    delta.Normalize();
    delta *= 3.5f;
    EVec3 fullAdjustedPoint = baseEyePoint + delta;
    return fullAdjustedPoint * m_ceilingAlpha + baseInterestPoint * (1.0f - ((const HeightFade*)this)->m_ceilingAlpha);
}

void HeightFade::SetCeilingForceInvisible(bool forceCeilingTransparent)
{ m_forceCeilingTransparent = forceCeilingTransparent; }

float HeightFade::GetWallAlpha(float p0) { return p0; }
