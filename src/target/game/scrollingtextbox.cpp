#include "target/game/scrollingtextbox.h"
#include "target/game/assets/shaders.h"

ScrollingTextBox::~ScrollingTextBox()
{
    if (m_pvTextColor)
    {
        delete m_pvTextColor;
    }
    if (m_pString)
    {
        delete[] m_pString;
    }
    _shaderman.DelRefAsync(kShader_ledmask, EResourceManager::ENABLE_CACHING);
    m_pLEDShader = NULL;
}

float ScrollingTextBox::GetBackShade() const { return 0.015625f; }
