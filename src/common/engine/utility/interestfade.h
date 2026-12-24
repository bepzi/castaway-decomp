#ifndef COMMON_ENGINE_UTILITY_INTERESTFADE_H
#define COMMON_ENGINE_UTILITY_INTERESTFADE_H

#include "common/base/core/e_vec3.h"
#include "common/engine/graphics/e_cullplane.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_vec4.h"

class EBound3;
class EInstance;
class EVec3;

class HeightFade
{
public:
    HeightFade() : m_ceilingAlpha(0.0f) {}
    void Reset();
    void Setup(const EVec3& eye);
    EVec3 GenerateAdjustedInterestPt(const EVec3& baseEyePoint, EVec3 baseInterestPoint);
    void SetCeilingForceInvisible(bool forceCeilingTransparent);
    float GetWallAlpha(float);

private:
    float m_viewHeight;
    float m_ceilingAlpha;
    bool m_forceCeilingTransparent;
    bool m_isEnabled;
};

class PyramidFade
{
public:
    enum InterestFadeType
    {
        kInterestFade_NoObjects = 0,
        kInterestFade_NonInteractableObjects = 1,
        kInterestFade_AllObjects = 2
    };

    static const int kMidLotInstance = -1;
    static const int kMaxExcludedInstances = 2;

public:
    void SetExcludeFromFadeHeight(float f) { m_excludeFromFadeHeight = f; }
    float GetExcludeFromFadeHeight() const { return m_excludeFromFadeHeight; }
    void SetAlphaMin(float f) { m_alphaMin = f; }
    float GetAlphaMin() const { return m_alphaMin; }
    void SetInstantFade(bool b) { m_isInstantFade = b; }
    bool GetInstantFade() const { return m_isInstantFade; }
    void SetInterestFade(PyramidFade::InterestFadeType t) { m_interestFade = t; }
    void SetSimPos(const EVec3& pos) { m_SimPos = pos; }
    void SetPointTest(bool b) { m_isPointTest = b; }
    PyramidFade();
    void Setup(const EVec3& eye, const EVec3* farPlaneCorners);
    void DeriveDepthData();
    bool IsOutsideFadeVolume(EInstance* instance, const EBound3& bounds) const;
    void SetEnabled(bool b);

    void* m_excludeFromFade[kMaxExcludedInstances];

private:
    ECullPlane m_planeRight;
    ECullPlane m_planeLeft;
    ECullPlane m_planeFar;
    ECullPlane m_planeBottom;
    ECullPlane m_planeTop;
    EVec2 m_farCenter;
    EVec2 m_depth;
    EVec2 m_depthSign;
    EVec3 m_CameraPos;
    EVec3 m_SimPos;
    unsigned char m_depthNegVertex[2];
    bool m_isEnabled;
    bool m_isPointTest;
    float m_excludeFromFadeHeight;
    float m_alphaMin;
    bool m_isInstantFade;
    PyramidFade::InterestFadeType m_interestFade;
};

class LineFade
{
public:
    LineFade()
        : m_eyePoint(0.0f)
        , m_interestPoint(0.0f)
        , m_eye2Interest(0.0f)
        , m_eye2InterestRecip(0.0f)
        , m_interestTestPoint(0.0f)
        , m_isEnabled(true)
    {
    }
    bool IsInterestPointInside2D(const EBound3& bounds) const
    {
        bool r = false;
        if (bounds.vMax.x > m_interestTestPoint.x && bounds.vMin.x < m_interestTestPoint.x &&
            bounds.vMax.y > m_interestTestPoint.y && bounds.vMin.y < m_interestTestPoint.y)
        {
            r = true;
        }
        return r;
    }
    void Setup(const EVec3& eye, const EVec3& interest);
    bool IsLineIntersected(const EBound3& bounds) const;
    void SetEnabled(bool b);

private:
    EVec3 m_eyePoint;
    EVec3 m_interestPoint;
    EVec3 m_eye2Interest;
    EVec3 m_eye2InterestRecip;
    EVec3 m_interestTestPoint;
    bool m_isEnabled;
};

class TrapezoidFade
{
public:
    enum TrapWall
    {
        kTrapWallLeft = 0,
        kTrapWallFar = 1,
        kTrapWallRight = 2,
        kTrapWallUnknown3 = 3,
        kTrapWallUnknown4 = 4
    };

    static const int kMaxTrapWalls = 5;

public:
    TrapezoidFade()
        : m_eye(0.0f)
        , m_up(0.0f)
        , m_interest(0.0f)
        , m_trapNearCenterPos(0.0f)
        , m_fadeRange(0.0f)
        , m_fadeDistNearSideOfFadeLine(0.0f)
        , m_fadeRecipricalRange(0.0f)
        , m_fadeMaxAlpha(0.0f)
        , m_fadeMinAlpha(0.0f)
        , m_fadeLowAlpha(0.0f)
        , m_bIn3D(false)
        , m_planeCount(0)
        , m_bEnabled(false)
        , m_parmsChanged(false)
    {
    }
    ~TrapezoidFade() {}
    void SetParms(float a, float b, float c, float d, float e, float f, float g, float h, bool in3D, int planeCount)
    {
        m_trapWidthAtEye = a;
        m_trapWidthAtInterest = b;
        m_fadeRange = c;
        m_fadeDistNearSideOfFadeLine = d;
        m_fadeRecipricalRange = e;
        m_fadeMaxAlpha = f;
        m_fadeMinAlpha = g;
        m_fadeLowAlpha = h;
        m_bIn3D = in3D;
        m_planeCount = planeCount;
        m_parmsChanged = true;
    }
    void Enable(bool b) { m_bEnabled = b; }
    void SetEye(const EVec3& v)
    {
        m_eye = v;
        m_parmsChanged = true;
    }
    void SetUp(const EVec3& v)
    {
        m_up = v;
        m_parmsChanged = true;
    }
    void SetInterest(const EVec3& v)
    {
        m_interest = v;
        m_parmsChanged = true;
    }
    void Setup();
    float CalcAlpha(const EBound3& bounds);

private:
    EVec3 m_eye;
    EVec3 m_up;
    EVec3 m_interest;
    EVec3 m_trapNearCenterPos;
    EBound3 m_trapBounds;
    float m_trapWidthAtEye;
    float m_trapWidthAtInterest;
    float m_fadeRange;
    float m_fadeDistNearSideOfFadeLine;
    float m_fadeRecipricalRange;
    float m_fadeMaxAlpha;
    float m_fadeMinAlpha;
    float m_fadeLowAlpha;
    bool m_bIn3D;
    int m_planeCount;
    bool m_bEnabled;
    bool m_parmsChanged;
    EVec4 m_trapWall[kMaxTrapWalls];
};

#endif
