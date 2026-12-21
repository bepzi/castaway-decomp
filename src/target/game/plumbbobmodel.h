#ifndef TARGET_GAME_PLUMBBOBMODEL_H
#define TARGET_GAME_PLUMBBOBMODEL_H

#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"

class ERC;
class ERModel;
class EVec2;

class PlumbBobModel
{
public:
    ERModel* GetModel() { return m_pModel; }
    PlumbBobModel();
    ~PlumbBobModel();
    unsigned int SetModel(unsigned int resId);
    unsigned int SetShadow(unsigned int resId);
    void DrawShadow(ERC* prc);
    void Update();
    void Draw(ERC* prc);
    void GetExtents(EVec2& extents) const;

    float m_scale;
    float m_zScale;
    float m_tilt;
    EVec3 m_position;
    float m_baseHeightOffset;
    float m_currentHeightOffset;
    bool m_bBob;
    bool m_bRotate;

private:
    ERModel* m_pModel;
    ERModel* m_pShadow;
    float m_bobTime;
    float m_bobTheta;
    int m_bobDir;
    EMat4 m_modelMatrix;
};

#endif
