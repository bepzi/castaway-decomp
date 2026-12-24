#ifndef COMMON_ENGINE_GRAPHICS_E_3DWINDOW_H
#define COMMON_ENGINE_GRAPHICS_E_3DWINDOW_H

#include "common/base/core/e_vec4.h"
#include "common/base/core/e_rect.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"
#include "common/engine/graphics/e_window.h"

class EBound3;
class EBoundSphere;
class EMat4;
class ERC;
class EVec2;
class EVec3;
class Quad;

struct EViewport
{
    EVec4 vScale;
    EVec4 vOffset;
};

enum EVisFlags
{
    E_VIS_CULLED = 1 << 0,
    E_VIS_FADE = 1 << 1,
    E_VIS_NEARCLIP = 1 << 2
};

enum EFrustumType
{
    E_FRUSTUM_FULL = 1,
    E_FRUSTUM_UPPER_RIGHT = 2,
    E_FRUSTUM_LOWER_LEFT = 3
};

enum EClipPlane
{
    E_CLIP_LEFT = 0,
    E_CLIP_RIGHT = 1,
    E_CLIP_TOP = 2,
    E_CLIP_BOTTOM = 3,
    E_CLIP_NEAR = 4
};

enum EViewCorner
{
    E_VIEW_UPPER_LEFT = 0,
    E_VIEW_UPPER_RIGHT = 1,
    E_VIEW_LOWER_LEFT = 2,
    E_VIEW_LOWER_RIGHT = 3
};

enum ETrapezoidIndex
{
    E_TRAP_TOP = 0,
    E_TRAP_TOP_WIDTH = 1,
    E_TRAP_BOTTOM = 2,
    E_TRAP_BOTTOM_WIDTH = 3
};

static const int kNumTrapezoidValues = E_TRAP_BOTTOM_WIDTH + 1;

class E3DWindow : public EWindow
{
public:
    static const int kNumClipPlanes = 5;

    virtual void Select(ERC* prc);
    TRect<float> GetViewport() const { return m_rViewportIn; }
    virtual void InputCoordinatesChanged();
    virtual void OutputCoordinatesChanged();
    virtual E3DWindow* Cast3DWindow() { return this; }
    EVec3& GetLookPos() { return m_lookPos; }
    EVec3& GetLookDir() { return m_lookDir; }
    const EMat4& GetNormalizedProjection() const { return m_mProjectionNormalized; }
    E3DWindow();
    void SetProjection(float fovYDegrees, float aspect, float nearPlane, float farPlane);
    void SetOrthoProjectionForUIHD(float left,
                                   float right,
                                   float bottom,
                                   float top,
                                   float nearPlane,
                                   float farPlane,
                                   float scale_x,
                                   float scale_y,
                                   float scale_z,
                                   float scale_x_correction,
                                   float scale_y_correction);
    void SetOrthoProjection(float left, float right, float bottom, float top, float nearPlane, float farPlane);
    void SetOrthoProjection(float width, float height, float nearPlane, float farPlane);
    void SetLookAt(const EMat4& mLookAt);
    void SetLookAt(const EVec3& eye, const EVec3& target, const EVec3& up);
    void SetViewport(const TRect<float>& rect);
    void CalcViewport();
    void CalcViewportInput();
    void CalcViewportStructures();
    int Test(const EBoundSphere& bs);
    int Test(const EBound3& box);
    int TestAsRect(const EBound3& box);
    void ProjectionMatrixChanged();
    void LookAtMatrixChanged();
    void CalcLookAtDotProjection();
    bool TransformToScreen(const EVec3& vWorld, EVec2& vScreenOut);
    bool TransformToScreen(const EVec3& vWorld, EVec3& vScreenOut, float zOffset);
    bool TransformToScreen(const EVec3& vWorld, EVec4& vScreenOut);
    void TransformToScreen(const EVec3* pWorld, EVec3* pScreenOut, int nVerts);
    bool TransformToWorld(const EVec2& vScreen, EVec3& vWorldOut);
    void GetFOVLengths(float* right, float* bottom);
    float GetFarPlaneHeight();
    void SetFrustumType(int type);
    void GetCenterAtZ(float z, EVec3& out);
    inline void GetFlatCornerAtZ(float z, EVec3& out, const EVec3& corner);
    void GetCornerAtZ(float z, EVec3& out, const EVec3& corner);
    void Get3DQuadFromScreenAtZ(float z, Quad* quad);
    void Get3DQuadFromScreenTrapAtZ(float z, const float* trap, Quad* quad);

    EMat4 m_mLookAt;
    EMat4 m_mLookAtPos;
    EMat4 m_mLookAtDotProjection;
    EMat4 m_mProjection;
    EMat4 m_mProjectionInv;
    EMat4 m_mProjectionNormalized;
    TRect<float> m_rViewportIn;
    TRect<float> m_rViewportOut;
    EViewport m_vpIn;
    EViewport m_vpOut;
    EVec3 m_lookPos;
    float m_fovY;
    EVec3 m_lookDir;
    float m_aspectRatio;
    EVec4 m_clipPlanes[kNumClipPlanes];
    float m_nearPlane;
    float m_fadePlane;
    float m_farPlane;
    unsigned char m_nearOffsets[kNumClipPlanes][3];
    unsigned char m_farOffsets[kNumClipPlanes][3];
    unsigned char pad[2];
    int m_frustumType;
    EVec3 m_corners[4];
};

#endif
