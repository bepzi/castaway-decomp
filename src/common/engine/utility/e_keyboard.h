#ifndef COMMON_ENGINE_UTILITY_E_KEYBOARD_H
#define COMMON_ENGINE_UTILITY_E_KEYBOARD_H

struct EKeyboardEvent
{ int m_unknown0[6]; };

class EKeyboard
{
private:
    bool m_bKeyboardHold;

public:
    virtual void LoadKeyboard();
    virtual void UnloadKeyboard();
    virtual void UpdateKeyboard();
    virtual bool IsKeyboardPresent();
    virtual int GetToggles();
    virtual int GetModifiers();
    virtual bool ReadKeyboardEvent(EKeyboardEvent*);
    virtual void SetLayout(int);
    virtual bool GetKeyboardState() { return m_bKeyboardHold; }
    virtual bool HoldKeyboard()
    {
        if (m_bKeyboardHold)
        {
            return false;
        }
        m_bKeyboardHold = true;
        return true;
    }
    virtual bool ReleaseKeyboard()
    {
        if (!m_bKeyboardHold)
        {
            return false;
        }
        m_bKeyboardHold = false;
        return true;
    }
    EKeyboard();
};

class EKeyboard;
extern EKeyboard* _pKeyboard;

#endif
