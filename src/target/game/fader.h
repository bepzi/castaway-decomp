#ifndef TARGET_GAME_FADER_H
#define TARGET_GAME_FADER_H

class Fader
{
public:
    enum StatusFlag
    {
        FADING_IN = 1 << 0,
        FADING_OUT = 1 << 1,
        FADED_IN = 1 << 2,
        FADED_OUT = 1 << 3,
        FADE_ACTIVE = 1 << 4
    };

public:
    Fader() : m_fFadeTimeMax(0.0f), m_fFadeTimeMaxInv(0.0f), m_fFadeTimeLeft(0.0f), m_status(0) {}
    ~Fader() {}
    void FadeActivate() { m_status = FADE_ACTIVE; }
    void FadeDeactivate() { m_status = 0; }
    void FadeIn(float fTime)
    {
        m_fFadeTimeLeft = fTime;
        m_fFadeTimeMax = fTime;
        m_fFadeTimeMaxInv = 1.0f / fTime;
        m_status = (m_status & ~(FADING_OUT | FADED_IN | FADED_OUT)) | FADING_IN;
    }
    void FadeOut(float fTime)
    {
        m_fFadeTimeLeft = fTime;
        m_fFadeTimeMax = fTime;
        // RETAIL BUG: fTime 0 (CasSceneDefault passes it) makes the inverse infinite and GetFadeOpacity NaN
        m_fFadeTimeMaxInv = 1.0f / fTime;
        m_status = (m_status & ~(FADING_IN | FADED_IN | FADED_OUT)) | FADING_OUT;
    }
    void FadeUpdate(float fDeltaTime)
    {
        if (!(m_status & FADE_ACTIVE) || m_fFadeTimeLeft == 0.0f)
        {
            m_status &= ~(FADING_OUT | FADED_IN | FADED_OUT);
            return;
        }

        m_fFadeTimeLeft -= fDeltaTime;
        if (m_fFadeTimeLeft <= 0.0f)
        {
            m_fFadeTimeLeft = 0.0f;
            if (m_status & FADING_IN)
            {
                m_status = (m_status & ~FADING_IN) | FADED_IN;
            }
            else if (m_status & FADING_OUT)
            {
                m_status = (m_status & ~FADING_OUT) | FADED_OUT;
            }
        }
    }
    bool IsFadingIn() { return (m_status & FADING_IN) != 0; }
    bool IsFadedIn() { return (m_status & FADED_IN) != 0; }
    bool IsFadingOut() { return (m_status & FADING_OUT) != 0; }
    bool IsFadedOut() { return (m_status & FADED_OUT) != 0; }
    bool IsActive() { return (m_status & FADE_ACTIVE) != 0; }

    float GetFadeOpacity()
    {
        if (m_status & FADING_IN)
        {
            return (m_fFadeTimeMax - m_fFadeTimeLeft) * m_fFadeTimeMaxInv;
        }
        else if (m_status & FADING_OUT)
        {
            return m_fFadeTimeLeft * m_fFadeTimeMaxInv;
        }
        else if (m_status & FADED_IN)
        {
            return 1.0f;
        }
        else if (m_status & FADED_OUT)
        {
            return 0.0f;
        }

        return 0.0f;
    }

private:
    float m_fFadeTimeMax;
    float m_fFadeTimeMaxInv;
    float m_fFadeTimeLeft;
    unsigned int m_status;
};

#endif
