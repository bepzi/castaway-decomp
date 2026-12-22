#ifndef TARGET_GAME_UI_TARGETS_PRGTARGET_H
#define TARGET_GAME_UI_TARGETS_PRGTARGET_H

#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uibase.h"

class PRGTarget : public UIObjectBase
{
public:
    static const int kNumStats = 13;
    static const int kNumSkills = 7;
    static const int kNumCareers = 10;
    static const int kFirstCareerStat = 11;
    static const int kLastCareerStat = kFirstCareerStat + kNumCareers - 1;
    static const int kMaxCareerPromotions = 9;
    static const int kMaxTotalPromotions = kNumCareers * kMaxCareerPromotions;

    enum Section
    {
        kSectionIndividual = 0,
        kSectionFamily = 1,
        kSectionTown = 2
    };

public:
    virtual ~PRGTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    PRGTarget(bool load_flash);
    void OnCancelKeyPressed(const char*, const char*);
    void SetTabState(bool b);
    void Shutdown();

private:
    bool m_bPRGLoaded;
    unsigned int m_ControllerFilterID;
    int m_SkipStats;
    int m_SkipSections;
};

#endif
