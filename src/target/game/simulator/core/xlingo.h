#ifndef TARGET_GAME_SIMULATOR_CORE_XLINGO_H
#define TARGET_GAME_SIMULATOR_CORE_XLINGO_H

#include "target/game/simulator/core/language.h"

class Behavior;
struct BehaviorNode;
class ObjSelector;
class StringBuffer;

class XObjLang : public Language
{
public:
    static const int kConstantIndexFromTemp = 0x7F;

public:
    virtual ~XObjLang() {}
    virtual void GetTreeTypeName(int, StringBuffer&);
    virtual void GetNodeText(Behavior*, short, const BehaviorNode*, StringBuffer&);
    virtual void GetPrimName(short, StringBuffer&);
    virtual int CountPrimitives();
    virtual bool IsSingleExit(const BehaviorNode*);

    virtual void (*GetSwizzler())(void*, int);

    XObjLang(ObjSelector* selector);
    static bool GetConstantsID(short id, short* constid, int* constidx);
    static void GetDialogIconList(StringBuffer& text);
    ObjSelector* GetSelector() { return fLangSelector; }

private:
    ObjSelector* fLangSelector;
};

#endif
