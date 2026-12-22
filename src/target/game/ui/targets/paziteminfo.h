#ifndef TARGET_GAME_UI_TARGETS_PAZITEMINFO_H
#define TARGET_GAME_UI_TARGETS_PAZITEMINFO_H

struct PAZItemInfo
{
    enum Action
    {
        kActionPlans = 0,
        kActionInventory = 1,
        kActionPersonalInfo = 2,
        kActionNeighborhood = 3,
        kActionOptions = 4,
        kActionGoals = 5,
        kActionCollectibles = 6,
        kActionWardrobe = 7,
        kActionSaveQuit = 8,
        kActionObjectCatalog = 9,
        kActionBuy = 10,
        kActionReturnToHUD = 12
    };

    int mItemID;
    const char* mFlashShaderName;
    unsigned int mShaderId;
    const char* mTabNameID;
    int mAcceptID;
    int mCancelID;
};

#endif
