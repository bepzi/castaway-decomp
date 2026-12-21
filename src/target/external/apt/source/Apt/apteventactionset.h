#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTEVENTACTIONSET_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTEVENTACTIONSET_H


struct AptEventActionBlock;

struct AptEventActionSet
{
    int nEventActions;
    AptEventActionBlock* aEventActions;
};

#endif
