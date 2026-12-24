#ifndef TARGET_GAME_IOBJTILEBOUNDRECT_H
#define TARGET_GAME_IOBJTILEBOUNDRECT_H

#include "common/base/core/e_vec4.h"
#include "target/game/simulator/core/ctilept.h"

class CTilePt;
class EVec2;

class EIObjTileBoundRect
{
public:
    EIObjTileBoundRect() { m_vLRBT.Set(0.0f); }
    EIObjTileBoundRect(const CTilePt& cPtIn) { Set(cPtIn); }
    ~EIObjTileBoundRect() {}
    bool PtInRect(float fx, float fy)
    {
        bool bIn = false;
        if (fx > m_vLRBT[0] && fx < m_vLRBT[1] && fy > m_vLRBT[2] && fy < m_vLRBT[3])
        {
            bIn = true;
        }
        return bIn;
    }
    void AddTilePt(const CTilePt& cPt);
    void Set(const CTilePt& cPtIn);
    bool PtInRect(const CTilePt& cPt);
    bool Contains(const EIObjTileBoundRect& other);
    void Clip(const EIObjTileBoundRect& other);
    float GetOverlapArea(const EIObjTileBoundRect& other);
    void GetCenter(EVec2& vOut);

protected:
    EVec4 m_vLRBT;
};

#endif
