#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTSTAGEMEMBERS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTSTAGEMEMBERS_H

#include <string.h>


struct StageMembers
{
    char* szName;
    int nIndex;
};


enum StageMemberId
{
    StageMember_align = 1,
    StageMember_height = 2,
    StageMember_width = 3,
    StageMember_scaleMode = 4,
    StageMember_addListener = 100,
    StageMember_removeListener = 101,
};


class StageMembersIndex
{
public:
    static StageMembers* in_word_set(const char* str, unsigned int len);
    static unsigned int hash(const char* str, unsigned int len);
};

#endif
