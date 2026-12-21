#ifndef TARGET_GAME_SIMULATOR_CORE_LANGUAGE_H
#define TARGET_GAME_SIMULATOR_CORE_LANGUAGE_H

class Behavior;
struct BehaviorNode;
class StringBuffer;

class Language
{
public:
    virtual ~Language() = 0;
    virtual void GetTreeTypeName(int, StringBuffer&) = 0;
    virtual void GetNodeText(Behavior*, short, const BehaviorNode*, StringBuffer&) = 0;
    virtual void GetPrimName(short, StringBuffer&) = 0;
    virtual int CountPrimitives() = 0;
    virtual bool IsSingleExit(const BehaviorNode*) { return false; }

    virtual void (*GetSwizzler())(void*, int) { return NULL; }
};

#endif
