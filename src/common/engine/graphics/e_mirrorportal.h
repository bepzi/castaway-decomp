#ifndef COMMON_ENGINE_GRAPHICS_E_MIRRORPORTAL_H
#define COMMON_ENGINE_GRAPHICS_E_MIRRORPORTAL_H

#include "common/base/core/e_vec3.h"

class E3DWindow;
struct EGEVert;
class EMat4;
class ERC;
class ERShader;
class EVec3;

class EMirrorPortal
{
public:
    static const int kMaxCorners = 4;

public:
    void SetProjectionParams(float fov, float nearPlane, float farPlane)
    {
        m_fov = fov;
        m_fNearPlane = nearPlane;
        m_fFarPlane = farPlane;
    }
    EMirrorPortal();
    ~EMirrorPortal();
    void SetNumCorners(int numCorners);
    void SetCorner(int i, const EVec3& v);
    void SetMirrorShader(unsigned int shaderId);
    void StartRendering(E3DWindow& win, ERC* prc);
    void StopRendering(E3DWindow& win, ERC* prc);
    void CalcMirrorMatrix();
    void InitRC(ERC* prc);
    void PushPortal(E3DWindow& win);
    void PopPortal(E3DWindow& win);
    void SelectMirrorShader(ERC* prc);
    void BuildPortalGeometry();
    void DrawPortal(ERC* prc);
    void DrawOutline(ERC* prc);
    void DrawNormal(ERC* prc);
    void DrawAxes(ERC* prc, float length);
    void DrawVolume(ERC* prc, const EVec3& offset);
    void DrawBoundCircle(ERC* prc);

private:
    float m_fov;
    EVec3 m_corners[kMaxCorners];
    EGEVert* m_verts;
    int m_numCorners;
    EMat4* m_prevLookAt;
    EMat4* m_mirrorMatrix;
    ERShader* m_mirrorShader;
    float m_fNearPlane;
    float m_fFarPlane;
    bool m_isRendering;
};

#endif
