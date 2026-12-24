#include "target/game/iobjtileboundrect.h"
#include "target/game/simulator/core/ctilept.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_math.h"

void EIObjTileBoundRect::AddTilePt(const CTilePt& cPt)
{
    if (!PtInRect(cPt))
    {
        EIObjTileBoundRect rNew(cPt);
        m_vLRBT[0] = (m_vLRBT[0] < rNew.m_vLRBT[0]) ? m_vLRBT[0] : rNew.m_vLRBT[0];
        m_vLRBT[2] = (m_vLRBT[2] < rNew.m_vLRBT[2]) ? m_vLRBT[2] : rNew.m_vLRBT[2];
        m_vLRBT[1] = (m_vLRBT[1] > rNew.m_vLRBT[1]) ? m_vLRBT[1] : rNew.m_vLRBT[1];
        m_vLRBT[3] = (m_vLRBT[3] > rNew.m_vLRBT[3]) ? m_vLRBT[3] : rNew.m_vLRBT[3];
    }
}

float EIObjTileBoundRect::GetOverlapArea(const EIObjTileBoundRect& other)
{
    EIObjTileBoundRect rClip(other);
    rClip.Clip(*this);
    if (rClip.m_vLRBT[0] < rClip.m_vLRBT[1] && rClip.m_vLRBT[2] < rClip.m_vLRBT[3])
    {
        return (rClip.m_vLRBT[1] - rClip.m_vLRBT[0]) * (rClip.m_vLRBT[3] - rClip.m_vLRBT[2]);
    }
    return 0.0f;
}

void EIObjTileBoundRect::Set(const CTilePt& cPtIn)
{
    float fx = cPtIn.GetX();
    float fy = cPtIn.GetY();
    m_vLRBT.Set(fx - 0.5f, 0.5f + fx, fy - 0.5f, 0.5f + fy);
}

bool EIObjTileBoundRect::Contains(const EIObjTileBoundRect& other)
{ return PtInRect(other.m_vLRBT[0], other.m_vLRBT[2]) && PtInRect(other.m_vLRBT[1], other.m_vLRBT[3]); }

void EIObjTileBoundRect::Clip(const EIObjTileBoundRect& other)
{
    m_vLRBT[1] = EMIN(m_vLRBT[1], other.m_vLRBT[1]);
    m_vLRBT[3] = EMIN(m_vLRBT[3], other.m_vLRBT[3]);
    m_vLRBT[0] = EMAX(m_vLRBT[0], other.m_vLRBT[0]);
    m_vLRBT[2] = EMAX(m_vLRBT[2], other.m_vLRBT[2]);
}

bool EIObjTileBoundRect::PtInRect(const CTilePt& cPt) { return PtInRect((float)cPt.GetX(), (float)cPt.GetY()); }

void EIObjTileBoundRect::GetCenter(EVec2& vOut)
{
    vOut[0] = m_vLRBT[0] + 0.5f * (m_vLRBT[1] - m_vLRBT[0]);
    vOut[1] = m_vLRBT[2] + 0.5f * (m_vLRBT[3] - m_vLRBT[2]);
}
