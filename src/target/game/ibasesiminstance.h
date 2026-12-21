#ifndef TARGET_GAME_IBASESIMINSTANCE_H
#define TARGET_GAME_IBASESIMINSTANCE_H

class ISimInstance;

enum CursFlag
{
    kCursFlagHighlightPlayer1 = 1 << 0,
    kCursFlagPlacementValid = 1 << 1,
    kCursFlagPlacementError = 1 << 2,
    kCursFlagHighlightPlayer2 = 1 << 3,
    kCursFlagUnknown5 = 1 << 5,
    kCursFlagHeld = 1 << 6,
    kCursFlagFollowsContainer = 1 << 7,
    kCursFlagParentingPropBone = 1 << 8
};

class IBaseSimInstance
{
public:
    virtual ~IBaseSimInstance();
    virtual void SetObjOrient() = 0;
    virtual void SetCursFlags(unsigned int) = 0;
    virtual unsigned int GetCursFlags() = 0;
    virtual ISimInstance* GetSimInstance() = 0;
    IBaseSimInstance() {}
};

#endif
