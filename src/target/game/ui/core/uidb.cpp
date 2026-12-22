#include "common/base/core/wcharutil.h"
#include "target/game/global.h"
#include "target/game/cas/simmodel.h"
#include "common/engine/graphics/e_graphics.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uiuserdrawcb.h"
#include "target/game/ui/core/uidraw.h"
#include "target/game/uidbdata.h"

#include "target/game/uidbdata.h"
#include <string.h>
#include "target/game/ui/core/uibase.h"

#include "target/game/ui/core/uidb.h"
#include "target/game/ui/targets/ingtarget.h"
#include "target/game/ui/targets/m2mtarget.h"
#include "target/game/cas/casmediator.h"
#include "target/game/aptauxpceorgl.h"
#include "common/engine/utility/e_memorycard_enums.h"
#include "common/base/stdio/ea_printf.h"

UIDBData s_UIDBTable[UIDB::kNumUIDBRecords];
bool UIDB::s_UIDBInitialized;

void UIDB::UIDBInit()
{
    if (s_UIDBInitialized)
    {
        return;
    }

    unsigned short* str;
    s_UIDBTable[0].name = "hours";
    s_UIDBTable[0].type = UIDBData::eUIDBInt;
    s_UIDBTable[0].idata = 12;

    s_UIDBTable[1].name = "mins";
    s_UIDBTable[1].type = UIDBData::eUIDBInt;
    s_UIDBTable[1].idata = 34;

    s_UIDBTable[2].name = "secs";
    s_UIDBTable[2].type = UIDBData::eUIDBInt;
    s_UIDBTable[2].idata = 56;

    s_UIDBTable[3].name = "meridian";
    s_UIDBTable[3].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"PM");
    s_UIDBTable[3].sdata = str;

    s_UIDBTable[4].name = "hours24";
    s_UIDBTable[4].type = UIDBData::eUIDBInt;
    s_UIDBTable[4].idata = 12;

    s_UIDBTable[5].name = "dayofweek";
    s_UIDBTable[5].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L" ");
    s_UIDBTable[5].sdata = str;

    s_UIDBTable[6].name = "simoleons";
    s_UIDBTable[6].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"");
    s_UIDBTable[6].sdata = str;

    s_UIDBTable[7].name = "simoleonsP2";
    s_UIDBTable[7].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"");
    s_UIDBTable[7].sdata = str;

    s_UIDBTable[8].name = "SelectedSaveGame";
    s_UIDBTable[8].type = UIDBData::eUIDBInt;
    s_UIDBTable[8].idata = DEVICE_MEMCARD1;

    s_UIDBTable[9].name = "XBoxSaveGameAdditionalBlocksRequired";
    s_UIDBTable[9].type = UIDBData::eUIDBInt;
    s_UIDBTable[9].idata = 912;

    s_UIDBTable[10].name = "Player1FirstName";
    s_UIDBTable[10].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, _globals.GetNewUIString("default_player1_first_name", NULL));
    s_UIDBTable[10].sdata = str;

    s_UIDBTable[11].name = "Player1LastName";
    s_UIDBTable[11].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, _globals.GetNewUIString("default_player1_last_name", NULL));
    s_UIDBTable[11].sdata = str;

    s_UIDBTable[12].name = "FamilyName";
    s_UIDBTable[12].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, _globals.GetNewUIString("default_player1_last_name", NULL));
    s_UIDBTable[12].sdata = str;

    s_UIDBTable[13].name = "CAS_mode";
    s_UIDBTable[13].type = UIDBData::eUIDBInt;
    s_UIDBTable[13].idata = CasMediator::kCasModeNewGame;

    s_UIDBTable[14].name = "CAS_gender";
    s_UIDBTable[14].type = UIDBData::eUIDBInt;
    s_UIDBTable[14].idata = SimModelTSC6::ConvertSpeciesToGenderIndex(Character::kSimFemale);

    s_UIDBTable[15].name = "CAS_lotnumber";
    s_UIDBTable[15].type = UIDBData::eUIDBInt;
    s_UIDBTable[15].idata = 0;

    s_UIDBTable[16].name = "CAS_neighborID";
    s_UIDBTable[16].type = UIDBData::eUIDBInt;
    s_UIDBTable[16].idata = -1;

    s_UIDBTable[17].name = "CAS_cfcModListStr";
    s_UIDBTable[17].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"0000000");
    s_UIDBTable[17].sdata = str;

    s_UIDBTable[18].name = "CAS_CurrentGameTime";
    s_UIDBTable[18].type = UIDBData::eUIDBInt;
    s_UIDBTable[18].idata = 0;

    s_UIDBTable[19].name = "Motive_Name";
    s_UIDBTable[19].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"Motive_Name");
    s_UIDBTable[19].sdata = str;

    s_UIDBTable[20].name = "Custom_Subst_1";
    s_UIDBTable[20].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"Empty Substitution!");
    s_UIDBTable[20].sdata = str;

    s_UIDBTable[21].name = "Custom_Subst_2";
    s_UIDBTable[21].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"Empty Substitution!");
    s_UIDBTable[21].sdata = str;

    s_UIDBTable[22].name = "Item_Count00";
    s_UIDBTable[22].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"0");
    s_UIDBTable[22].sdata = str;

    s_UIDBTable[23].name = "Item_Count01";
    s_UIDBTable[23].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"1");
    s_UIDBTable[23].sdata = str;

    s_UIDBTable[24].name = "Item_Count02";
    s_UIDBTable[24].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"2");
    s_UIDBTable[24].sdata = str;

    s_UIDBTable[25].name = "Item_Count03";
    s_UIDBTable[25].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"3");
    s_UIDBTable[25].sdata = str;

    s_UIDBTable[26].name = "Item_Count04";
    s_UIDBTable[26].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"4");
    s_UIDBTable[26].sdata = str;

    s_UIDBTable[27].name = "Item_Count05";
    s_UIDBTable[27].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"5");
    s_UIDBTable[27].sdata = str;

    s_UIDBTable[28].name = "Item_Count06";
    s_UIDBTable[28].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"6");
    s_UIDBTable[28].sdata = str;

    s_UIDBTable[29].name = "Item_Count07";
    s_UIDBTable[29].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"7");
    s_UIDBTable[29].sdata = str;

    s_UIDBTable[30].name = "Item_Count08";
    s_UIDBTable[30].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"8");
    s_UIDBTable[30].sdata = str;

    s_UIDBTable[31].name = "Item_Count09";
    s_UIDBTable[31].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"9");
    s_UIDBTable[31].sdata = str;

    s_UIDBTable[32].name = "Item_Count10";
    s_UIDBTable[32].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"10");
    s_UIDBTable[32].sdata = str;

    s_UIDBTable[33].name = "Item_Count11";
    s_UIDBTable[33].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"11");
    s_UIDBTable[33].sdata = str;

    s_UIDBTable[34].name = "PDA_Mode";
    s_UIDBTable[34].type = UIDBData::eUIDBInt;
    s_UIDBTable[34].idata = 0;

    s_UIDBTable[35].name = "PlayerNumber";
    s_UIDBTable[35].type = UIDBData::eUIDBInt;
    s_UIDBTable[35].idata = 0;

    s_UIDBTable[36].name = "INV_Mode";
    s_UIDBTable[36].type = UIDBData::eUIDBInt;
    s_UIDBTable[36].idata = 0;

    s_UIDBTable[37].name = "INV_LotNumber";
    s_UIDBTable[37].type = UIDBData::eUIDBInt;
    s_UIDBTable[37].idata = 0;

    s_UIDBTable[38].name = "MEM_source";
    s_UIDBTable[38].type = UIDBData::eUIDBInt;
    s_UIDBTable[38].idata = -1;

    s_UIDBTable[39].name = "MEM_result";
    s_UIDBTable[39].type = UIDBData::eUIDBInt;
    s_UIDBTable[39].idata = M2MTarget::kMemResultCancelled;

    s_UIDBTable[40].name = "DisableAnalogNavigation";
    s_UIDBTable[40].type = UIDBData::eUIDBInt;
    s_UIDBTable[40].idata = 0;

    s_UIDBTable[41].name = "ButtonHelpIndex";
    s_UIDBTable[41].type = UIDBData::eUIDBInt;
    s_UIDBTable[41].idata = 0;

    s_UIDBTable[42].name = "ScreenWidth";
    s_UIDBTable[42].type = UIDBData::eUIDBInt;
    s_UIDBTable[42].idata = _pGfx->GetActualScreenXSize();

    s_UIDBTable[43].name = "ScreenHeight";
    s_UIDBTable[43].type = UIDBData::eUIDBInt;
    s_UIDBTable[43].idata = _pGfx->GetActualScreenYSize();

    s_UIDBTable[44].name = "INV_BLD_item_count";
    s_UIDBTable[44].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    ewcscpy(str, (const unsigned short*)L"0");
    s_UIDBTable[44].sdata = str;

    s_UIDBTable[45].name = "ING_Mode";
    s_UIDBTable[45].type = UIDBData::eUIDBInt;
    s_UIDBTable[45].idata = kModeViewIngredients;

    s_UIDBTable[46].name = "ING_FoodID";
    s_UIDBTable[46].type = UIDBData::eUIDBInt;
    s_UIDBTable[46].idata = 0;

    s_UIDBTable[47].name = "unlock_aspiration_points";
    s_UIDBTable[47].type = UIDBData::eUIDBString;
    str = (unsigned short*)MainHeap()->MallocWrapper(kStringSize * sizeof(*str), 0);
    str[0] = 0;
    s_UIDBTable[47].sdata = str;

    s_UIDBTable[48].name = "MoodMeter";
    s_UIDBTable[48].type = UIDBData::eUIDBInt;
    s_UIDBTable[48].idata = 0;

    s_UIDBInitialized = true;
}

void UIDB::UIDBShutdown()
{
    for (int i = 0; i < kNumUIDBRecords; i++)
    {
        if (s_UIDBTable[i].type != UIDBData::eUIDBString)
        {
            continue;
        }

        if (s_UIDBTable[i].sdata)
        {
            MainHeap()->Free(s_UIDBTable[i].sdata);
            s_UIDBTable[i].sdata = NULL;
        }
        s_UIDBTable[i].type = UIDBData::eUIDBNone;
    }
    s_UIDBInitialized = false;
}

int UIDB::UIDBGetInt(const char* nameString)
{
    if (!s_UIDBInitialized)
    {
        return 0;
    }

    UIDBData* record = UIDBFindRecord(nameString, UIDBData::eUIDBInt);
    if (record)
    {
        return record->idata;
    }
    return 0;
}

float UIDB::UIDBGetFloat(const char* nameString)
{
    if (!s_UIDBInitialized)
    {
        return 0.0f;
    }

    UIDBData* record = UIDBFindRecord(nameString, UIDBData::eUIDBFloat);
    if (record)
    {
        return record->fdata;
    }
    return 0.0f;
}

unsigned short* UIDB::UIDBGetString(const char* nameString)
{
    if (!s_UIDBInitialized)
    {
        return NULL;
    }

    UIDBData* record = UIDBFindRecord(nameString, UIDBData::eUIDBString);
    if (record)
    {
        return record->sdata;
    }
    return NULL;
}

bool UIDB::UIDBSetInt(const char* nameString, int value)
{
    if (!s_UIDBInitialized)
    {
        return false;
    }

    UIDBData* record = UIDBFindRecord(nameString, UIDBData::eUIDBInt);
    if (record)
    {
        record->idata = value;
        return true;
    }
    return false;
}

bool UIDB::UIDBSetFloat(const char* nameString, float value)
{
    if (!s_UIDBInitialized)
    {
        return false;
    }

    UIDBData* record = UIDBFindRecord(nameString, UIDBData::eUIDBFloat);
    if (record)
    {
        record->fdata = value;
        return true;
    }
    return true; // POTENTIAL RETAIL BUG: should be false
}

bool UIDB::UIDBSetString(const char* nameString, const unsigned short* dataString)
{
    if (!s_UIDBInitialized)
    {
        return false;
    }

    UIDBData* record = UIDBFindRecord(nameString, UIDBData::eUIDBString);
    if (record)
    {
        int n = ewcslen(dataString);
        if (n >= kStringSize)
        {
            n = kStringSize - 1;
        }

        ewcsncpy(record->sdata, dataString, n);
        ewcscpy(record->sdata + n, (const unsigned short*)L"");
        return true;
    }
    return false;
}

UIDBData* UIDB::UIDBFindRecord(const char* nameString, UIDBData::eUIDBDataType type)
{
    UIDBData* record;
    int i = 0;
    bool found = false;
    do
    {
        record = &s_UIDBTable[i];
        if (record->type == type && strcmp(record->name, nameString) == 0)
        {
            found = true;
        }
    } while (!found && ++i < kNumUIDBRecords);

    if (found)
    {
        return record;
    }
    return NULL;
}

UIDBTarget::UIDBTarget()
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &UIDBTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &UIDBTarget::SetVariable);
    m_getlocFtor =
        makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &UIObjectBase::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &UIObjectBase::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "UIDBTarget";
    UIObjectBaseInit();

    InstallGetVariableCommand("uidb:");
    InstallSetVariableCommand("uidb:");
}

UIDBTarget::~UIDBTarget() { UIObjectBaseClean(); }

void UIDBTarget::SetVariable(const char* szVar, const char* szValue)
{
    // POTENTIAL RETAIL BUG: null check after use
    int len = strlen(szVar);
    if (!len || !szVar || !szValue)
    {
        return;
    }

    char type[kTypeSize];
    char name[kNameSize];
    type[0] = 0;
    name[0] = 0;

    int colons = 0;
    int t = 0;
    int n = 0;
    for (int i = 0; i < len; i++)
    {
        if (szVar[i] == ':')
        {
            colons++;
        }
        else if (colons == kNamePartType)
        {
            type[t++] = szVar[i];
            type[t] = 0;
        }
        else if (colons == kNamePartName)
        {
            name[n++] = szVar[i];
            name[n] = 0;
        }
    }

    t = strlen(type);
    n = strlen(name);
    if (colons != kNamePartName || !strlen(type) || !strlen(name))
    {
        return;
    }

    if (type[0] == UIDBData::eUIDBInt)
    {
        int i;
        Sscanf(szValue, "%d", &i);
        UIDB::UIDBSetInt(name, i);
    }
    else if (type[0] == UIDBData::eUIDBFloat)
    {
        float f = AtoF(szValue);
        UIDB::UIDBSetFloat(name, f);
    }
    else if (type[0] == UIDBData::eUIDBString)
    {
        // POTENTIAL RETAIL BUG: szValue is UTF-8
        UIDB::UIDBSetString(name, (const unsigned short*)szValue);
    }
}

char* UIDBTarget::GetVariable(const char* szVar)
{
    // POTENTIAL RETAIL BUG: null check after use
    int len = strlen(szVar);
    if (!len || !szVar)
    {
        return NULL;
    }

    char* szString = (char*)SimsAptMalloc(32);
    szString[0] = 0;

    char type[kTypeSize];
    char name[kNameSize];
    type[0] = 0;
    name[0] = 0;

    int colons = 0;
    int t = 0;
    int n = 0;
    for (int i = 0; i < len; i++)
    {
        if (szVar[i] == ':')
        {
            colons++;
        }
        else if (colons == kNamePartType)
        {
            type[t++] = szVar[i];
            type[t] = 0;
        }
        else if (colons == kNamePartName)
        {
            name[n++] = szVar[i];
            name[n] = 0;
        }
    }

    t = strlen(type);
    n = strlen(name);

    if (type[0] == UIDBData::eUIDBInt)
    {
        int data = UIDB::UIDBGetInt(name);
        Sprintf(szString, "%d", data);
        len = strlen(szString);
        return szString;
    }
    else if (type[0] == UIDBData::eUIDBFloat)
    {
        float data = UIDB::UIDBGetFloat(name);
        Sprintf(szString, "%f", data);
        len = strlen(szString);
        return szString;
    }
    else if (type[0] == UIDBData::eUIDBString)
    {
        unsigned short* dataString = UIDB::UIDBGetString(name);
        if (dataString)
        {
            char* returnString = (char*)SimsAptMalloc(8192);
            UCS2ToUTF8(dataString, ewcslen(dataString) + 1, returnString);
            SimsAptFreeFunc(szString);
            len = strlen(returnString);
            return returnString;
        }
    }

    SimsAptFreeFunc(szString);
    return NULL;
}
