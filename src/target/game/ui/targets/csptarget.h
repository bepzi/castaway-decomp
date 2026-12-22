#ifndef TARGET_GAME_UI_TARGETS_CSPTARGET_H
#define TARGET_GAME_UI_TARGETS_CSPTARGET_H

#include "target/game/cas/ezodiac.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"

class Neighbor;

class CSPTarget : public UIObjectBase, public HelpDialogCallback
{
public:
    static const int kNumTabs = 3;
    static const int kNumJobs = 4;
    static const int kNumSkillIcons = 6;
    static const int kNumZodiacIcons = kNumZodiacSigns + 1;

    enum eTabs
    {
        eTabs_None = -1,
        eTabs_Career = 0,
        eTabs_Skills = 1,
        eTabs_Personality = 2
    };

    enum eJobs
    {
        eJobs_Collector = 0,
        eJobs_Cook = 1,
        eJobs_Fisherman = 2,
        eJobs_Gatherer = 3,
        eJobs_None = 4
    };

    enum eSkills
    {
        eSkills_Cooking = 0,
        eSkills_Mechanical = 1,
        eSkills_Charisma = 2,
        eSkills_Body = 3,
        eSkills_Logic = 4,
        eSkills_Creativity = 5,
        eSkills_Cleaning = 6,

        eSkills_COUNT
    };

public:
    virtual ~CSPTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void onHelpDialogSelection(int);
    CSPTarget(CSPTarget::eTabs currentTab, bool load_flash);
    void ChangeSelectedTab(CSPTarget::eTabs newTab, bool bHI);
    void SetupJob(Neighbor* n);
    void SetupSkills(const Neighbor* n);
    void SetupPersonality(Neighbor* n);

private:
    bool m_CSPLoaded;
    CSPTarget::eTabs m_selectedTab;
    unsigned int m_ControllerFilterID;
    int m_jobID;
    bool m_isMale;
    int m_skillValues[eSkills_COUNT];
    int m_zodiacValues[kNumPersonalityTraits];
    int m_zodiacSign;
    BString2 m_zodiacSignStr;
    HelpDialog m_helpDialog;
    UIReflow m_reflow;
};

#endif
