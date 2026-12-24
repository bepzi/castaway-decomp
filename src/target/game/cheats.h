#ifndef TARGET_GAME_CHEATS_H
#define TARGET_GAME_CHEATS_H

#include "target/game/cheats_enums.h"
#include "common/engine/utility/e_debugmenu.h"
#include "target/game/simulator/utility/thashlist.h"

class ECheatDMI;
class ECheatLookup;
class EFile;
class EGlobal;

enum CheatType
{
    CHEAT_TYPE_NONE = 0,
    CHEAT_TYPE_VERSION = 1,
    CHEAT_TYPE_BOOL = 2,
    CHEAT_TYPE_U8 = 3,
    CHEAT_TYPE_S8 = 4,
    CHEAT_TYPE_LOG_LEVEL = 5,
    CHEAT_TYPE_S16 = 6,
    CHEAT_TYPE_STRING = 7,
    CHEAT_TYPE_FLOAT = 8,

    CHEAT_TYPE_MAX
};

class ECheatDMI : public EDebugMenuItem
{
public:
    virtual void GetDescription(char* szBuffer, int bufLen);
    virtual void GetValue(char* szBuffer);
    virtual void ButtonPress(EDebugMenuButton button);
    virtual void ButtonPress(EDebugMenuButton button, float f);
    virtual CheatType GetType();
    virtual void* GetVariable();
    ECheatDMI(ECheatLookup* pVariable) { m_pVariable = pVariable; }

private:
    ECheatLookup* m_pVariable;
};

class ECheatLookup
{
public:
    ECheatLookup(int index,
                 const char* name,
                 CheatType type,
                 void* pVar,
                 const char* pDescr,
                 bool extraNewLine,
                 bool addToMenu);
    unsigned int hash() const;
    static unsigned int hash(const char* name);
    bool compare(const char* name) const;
    void WriteCheat(EFile* pFile, int& cnt);
    const char* GetName() const { return m_name; }
    CheatType GetType() const { return m_type; }
    void* GetVarPointer() { return m_pVar; }
    bool AddToMenu() const { return m_bAddToMenu; }

    void SetDebugMenuItem(ECheatDMI* pDMI) { m_pDMI = pDMI; }

    ECheatDMI* GetDebugMenuItem() { return m_pDMI; }

    void destroy() { delete this; }

    ECheatLookup* pNextHash;

private:
    int m_index;
    char m_name[64];
    const char* m_pDescription;
    CheatType m_type;
    void* m_pVar;
    bool m_bAddToMenu;
    bool m_bExtraNewLine;
    ECheatDMI* m_pDMI;
};

class ECheats
{
public:
    ECheats();
    ~ECheats();
    void Init(const EGlobal& Globals);
    void Reset();
    void EmptyLookupList();
    void ReadCheatsFile();
    void WriteCheatsFile();
    void Update() const;
    void EnableCheats();
    void DisableCheats();

protected:
    HashList<ECheatLookup, char*, 64> m_cheatLookup;
    int m_nextCheatIndex;
    bool m_AlreadyReadCheatsFromFile;
    bool m_bCheatsOn;
};

#endif
