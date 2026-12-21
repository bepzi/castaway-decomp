#ifndef TARGET_GAME_CAS_CASEVENT_H
#define TARGET_GAME_CAS_CASEVENT_H

class CasEvent
{
public:
    enum EventCategory
    {
        CATEGORY_INIT_CHAR = 0,
        CATEGORY_RESET_CHAR = 1,
        CATEGORY_CHANGE_FOCUS = 2,
        CATEGORY_STORE_CHAR = 3,
        CATEGORY_CHANGE_CHAR = 4,
        CATEGORY_MORPH_CHAR = 5,
        CATEGORY_RESET_CHAR_DRAW = 6,
        CATEGORY_SET_MORPH_REGION = 7
    };

public:
    virtual ~CasEvent() = 0;
    virtual void Log() const = 0;
    CasEvent::EventCategory GetCategory() const { return m_category; }
    void SetCategory(CasEvent::EventCategory category) { m_category = category; }

private:
    CasEvent::EventCategory m_category;
};

#endif
