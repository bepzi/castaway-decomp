#include "common/engine/resource/e_rmodel.h"
#include "target/game/plumbbobmodel.h"
#include "plumbbob.h"
#include "common/engine/graphics/e_rc.h"
#include "common/base/core/e_math.h"
#include "common/engine/core/e_engine.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_vec2.h"
#include "common/base/e_standard_macros.h"

PlumbBobModel::PlumbBobModel()
    : m_scale(1.0f)
    , m_zScale(1.0f)
    , m_tilt(0.0f)
    , m_position(EVec3(0.0f))
    , m_baseHeightOffset(PlumbBob::s_plumbBobParms.m_height)
    , m_currentHeightOffset(0.0f)
    , m_bBob(false)
    , m_bRotate(false)
    , m_pModel(NULL)
    , m_pShadow(NULL)
    , m_bobTime(0.0f)
    , m_bobTheta(0.0f)
    , m_bobDir(0)
    , m_modelMatrix()
{
}

PlumbBobModel::~PlumbBobModel()
{
    SAFE_DEL_REF(m_pModel);
    SAFE_DEL_REF(m_pShadow);
}

unsigned int PlumbBobModel::SetModel(unsigned int resId)
{
    unsigned int nOldID = 0;
    if (m_pModel)
    {
        nOldID = m_pModel->GetResId();
    }
    if (resId != nOldID)
    {
        SAFE_DEL_REF(m_pModel);
        if (resId)
        {
            m_pModel = _modelman.AddRef(resId, NULL, 0);
        }
    }
    return nOldID;
}

unsigned int PlumbBobModel::SetShadow(unsigned int resId)
{
    unsigned int nOldID = 0;
    if (m_pShadow)
    {
        nOldID = m_pShadow->GetResId();
    }
    if (resId != nOldID)
    {
        SAFE_DEL_REF(m_pShadow);
        if (resId)
        {
            m_pShadow = _modelman.AddRef(resId, NULL, 0);
        }
    }
    return nOldID;
}

void PlumbBobModel::DrawShadow(ERC* prc)
{
    EMat4 mat;
    if (m_pShadow)
    {
        mat.Id();
        mat[3] = m_position;
        mat[3][2] = 0.0f;
        mat.PreScale(m_pShadow->m_scaler);
        prc->ModelMatrix(&mat);
        m_pShadow->Draw(prc);
    }
}

void PlumbBobModel::Update()
{
    if (m_pModel)
    {
        m_modelMatrix.Id();
        if (m_bRotate)
        {
            m_bobTheta += PlumbBob::s_plumbBobParms.m_bobThetaScale * _dt;
            m_bobTheta = m_bobTheta < 7.0f * PI / 4.0f ? TWO_PI : (m_bobTheta > TWO_PI ? 7.0f * PI / 4.0f : m_bobTheta);
            m_modelMatrix.RotateZ(m_bobTheta);
        }
        m_currentHeightOffset = m_baseHeightOffset;
        if (m_bBob)
        {
            m_bobTime += _dt;
            if (m_bobTime > 2.0f * PlumbBob::s_plumbBobParms.m_pi_burp_dur)
            {
                m_bobTime = 0.0f;
                m_bobDir = 1 - m_bobDir;
            }
            float mu = 0.5f * m_bobTime * PlumbBob::s_plumbBobParms.m_recip_pi_burp_dur;
            m_currentHeightOffset += BlendFloat(mu, PlumbBob::s_plumbBobParms.m_bobRange[m_bobDir],
                                                PlumbBob::s_plumbBobParms.m_bobRange[1 - m_bobDir]);
        }
        if (0.0f != ((const PlumbBobModel*)this)->m_tilt)
        {
            m_modelMatrix.PostRotateX(m_tilt);
        }
        m_modelMatrix[3] = m_position;
        m_modelMatrix.PreScale(m_scale, m_scale, ((const PlumbBobModel*)this)->m_scale * m_zScale);
        if (m_scale > 1.0f)
        {
            float additionalScale = m_scale - 1.0f;
            float modelHalfHeight =
                0.5f * (m_pModel->m_scaler * (m_pModel->m_localBoundBox.vMax[2] - m_pModel->m_localBoundBox.vMin[2]));
            float additionalOffset = modelHalfHeight * additionalScale;
            m_currentHeightOffset += additionalOffset;
        }
        m_modelMatrix[3][2] += m_currentHeightOffset;
        m_modelMatrix.PreScale(m_pModel->m_scaler);
    }
}

void PlumbBobModel::Draw(ERC* prc)
{
    if (m_pModel)
    {
        prc->ModelMatrix(&m_modelMatrix);
        m_pModel->Draw(prc);
    }
}

void PlumbBobModel::GetExtents(EVec2& extents) const
{
    if (m_pModel)
    {
        EBound3& bound = m_pModel->m_boundBox;
        extents.x = m_scale * (m_pModel->m_scaler * bound.Width());
        extents.y = m_baseHeightOffset + m_position.z;
        float halfHeight = 0.5f * (m_pModel->m_scaler * bound.Depth());
        if (m_scale > 1.0f)
        {
            extents.y += (m_scale - 1.0f) * halfHeight;
        }
        extents.y += m_zScale * (halfHeight * m_scale);
    }
}
