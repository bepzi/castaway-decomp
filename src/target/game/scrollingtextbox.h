#ifndef TARGET_GAME_SCROLLINGTEXTBOX_H
#define TARGET_GAME_SCROLLINGTEXTBOX_H

#include "common/base/core/e_vec2.h"

class ERC;
class ERShader;
class EVec4;

class ScrollingTextBox
{
public:
    ScrollingTextBox(const unsigned short* pText, const EVec4& vColor, float fPointSize);
    ScrollingTextBox();
    virtual ~ScrollingTextBox();
    void SetBounds(float fLeft, float fRight, float fTop, float fBottom);
    void SetScrollVelocity(float fX, float fY);
    void Draw(ERC* prc);
    void Update(float fTime);
    void SetTextSubOffset(float fX, float fY);
    float GetBackShade() const;

private:
    unsigned short* m_pString;
    EVec2 m_vTL;
    EVec2 m_vBR;
    EVec2 m_vScrollVelocity;
    EVec2 m_vCurPos;
    EVec4* m_pvTextColor;
    float m_fTextPointSize;
    EVec2 m_vTextSize;
    EVec2 m_vTextSubOffset;
    ERShader* m_pLEDShader;
};

#endif
