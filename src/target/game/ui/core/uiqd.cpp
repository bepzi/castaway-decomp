#include "target/game/ui/core/uiqd.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/targets/k2ytarget.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/resource/e_rflash.h"
#include "target/game/ui/targets/knltarget.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/global.h"
#include "common/engine/utility/e_memorycard_enums.h"
#include "common/base/core/wcharutil.h"
#include "common/base/stdio/ea_printf.h"
#include <string.h>

UIQDTarget::UIQDTarget()
{
    UI_OBJECT_BASE_INIT(UIQDTarget, "UIQDTarget");
    InstallGetVariableCommand("qd:");
}

UIQDTarget::~UIQDTarget() { UIObjectBaseClean(); }

char* UIQDTarget::GetVariable(const char* szVar)
{
    // POTENTIAL RETAIL BUG: null check after use
    int len = strlen(szVar);
    if (len < kMinVariableLength || !szVar)
    {
        return NULL;
    }

    unsigned short* szString = (unsigned short*)SimsAptMalloc(kLocalizableStringSize * sizeof(*szString));
    szString[0] = 0;

    char table[kTableNameSize];
    char unknownPart[kUnknownPartSize];
    char row[kRowNameSize];
    table[0] = 0;
    unknownPart[0] = 0;
    row[0] = 0;

    int colons = 0;
    int t = 0;
    int u = 0;
    int r = 0;
    for (int i = 0; i < len; i++)
    {
        if (szVar[i] == ':')
        {
            colons++;
        }
        else if (colons == kNamePartTable)
        {
            table[t++] = szVar[i];
            table[t] = 0;
        }
        else if (colons == kNamePartUnknown2)
        {
            unknownPart[u++] = szVar[i];
            unknownPart[u] = 0;
        }
        else if (colons == kNamePartRow)
        {
            row[r++] = szVar[i];
            row[r] = 0;
        }
    }

    E_ASSERT(strlen(table) > 0);
    E_ASSERT(strlen(table) < kTableNameSize);
    E_ASSERT(strlen(row) > 0);
    E_ASSERT(strlen(row) < kRowNameSize);

    const unsigned short* elocstring;
    if (strcmp("NewUIStrings", table) == 0)
    {
        elocstring = _globals.GetNewUIString(row, NULL);
        ewcscpy(szString, elocstring);
    }
    else if (strcmp("PDAStrings", table) == 0)
    {
        elocstring = _globals.GetPDAString(row);
        ewcscpy(szString, elocstring);
    }
    else if (strcmp("HouseData", table) == 0)
    {
        elocstring = _globals.HouseNameText(row);
        ewcscpy(szString, elocstring);
    }

    UIQDSubstitutionStrings(szString);
    const int kOutStringSize = 8192;
    char* outString = (char*)SimsAptMalloc(kOutStringSize);
    UCS2ToUTF8(szString, ewcslen(szString) + 1, outString);
    SimsAptFreeFunc(szString);
    E_ASSERT(strlen(outString) < kOutStringSize);
    return outString;
}

unsigned short* UIQDTarget::GetQuickdataText(const char* szVar)
{
    // POTENTIAL RETAIL BUG: null check after use
    int len = strlen(szVar);
    if (len < kMinVariableLength || !szVar)
    {
        return NULL;
    }

    char table[kTableNameSize];
    char unknownPart[kUnknownPartSize];
    char row[kRowNameSize];
    table[0] = 0;
    unknownPart[0] = 0;
    row[0] = 0;

    int colons = 0;
    int t = 0;
    int u = 0;
    int r = 0;
    for (int i = 0; i < len; i++)
    {
        if (szVar[i] == ':')
        {
            colons++;
        }
        else if (colons == kNamePartTable)
        {
            table[t++] = szVar[i];
            table[t] = 0;
        }
        else if (colons == kNamePartUnknown2)
        {
            unknownPart[u++] = szVar[i];
            unknownPart[u] = 0;
        }
        else if (colons == kNamePartRow)
        {
            row[r++] = szVar[i];
            row[r] = 0;
        }
    }

    E_ASSERT(strlen(table) > 0);
    E_ASSERT(strlen(table) < kTableNameSize);
    E_ASSERT(strlen(row) > 0);
    E_ASSERT(strlen(row) < kRowNameSize);

    unsigned short* szText = NULL;
    if (strcmp("NewUIStrings", table) == 0)
    {
        const unsigned short* elocstring = _globals.GetNewUIString(row, NULL);
        szText = (unsigned short*)elocstring;
    }
    else if (strcmp("PDAStrings", table) == 0)
    {
        const unsigned short* elocstring = _globals.GetPDAString(row);
        szText = (unsigned short*)elocstring;
    }
    else if (strcmp("HouseData", table) == 0)
    {
        const unsigned short* elocstring = _globals.HouseNameText(row);
        szText = (unsigned short*)elocstring;
    }
    else if (strcmp("HUDStrings", table) == 0)
    {
        const unsigned short* elocstring = _globals.GetNewUIString(row, NULL);
        szText = (unsigned short*)elocstring;
    }

    return szText;
}

bool UIQDTarget::UIQDSubstitutionStrings(unsigned short* szString)
{
    bool rc = false;
    int len = ewcslen(szString);
    if (ewcschr(szString, '<'))
    {
        // POTENTIAL RETAIL BUG: can overflow tString
        unsigned short* tString = (unsigned short*)MainHeap()->MallocWrapper(2048 * sizeof(*tString), 0);
        tString[0] = 0;

        int t = 0;
        int i = 0;
        bool done = false;
        do
        {
            if (szString[i] == L'<')
            {
                if (ewcsncmp(&szString[i], (const unsigned short*)L"<money2>", 8) == 0)
                {
                    i += 8;
                    const unsigned short* strMoney = UIDB::UIDBGetString("simoleonsP2");
                    ewcscat(tString, strMoney);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<money>", 7) == 0)
                {
                    i += 7;
                    const unsigned short* strMoney = UIDB::UIDBGetString("simoleons");
                    ewcscat(tString, strMoney);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<pet_points>", 12) == 0)
                {
                    i += 12;
                    unsigned short buffer[32];
                    ewcscpy(buffer, (const unsigned short*)L"Subst. Failed");
                    ewcscat(tString, buffer);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<atm_simoleons>", 15) == 0)
                {
                    i += 15;
                    unsigned short buffer[32];
                    UIObjectBase::makeNumberString(UISimulatorSupport::GetSimoleonsPerPetPoint(), buffer);
                    ewcscat(tString, buffer);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<atm_pet_points>", 16) == 0)
                {
                    i += 16;
                    unsigned short buffer[32];
                    UIObjectBase::makeNumberString(1, buffer);
                    ewcscat(tString, buffer);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<kennel_cost>", 13) == 0)
                {
                    i += 13;
                    unsigned short buffer[32];
                    UIObjectBase::makePetPointString(KNLTarget::GetCostPerDay(), buffer, true);
                    ewcscat(tString, buffer);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<#>", 3) == 0)
                {
                    i += 3;
                    int mc = UIDB::UIDBGetInt("SelectedSaveGame");
#if defined(EA_PLATFORM_REVOLUTION)
                    if (mc == DEVICE_MEMCARD1)
                    {
                        ewcscat(tString, (const unsigned short*)L"A");
                    }
                    else
                    {
                        ewcscat(tString, (const unsigned short*)L"B");
                    }
#else
                    BString2 bStr;
                    char convertStr[16];
                    Sprintf(convertStr, "%d", mc + 1);
                    bStr.assignDebug(convertStr);
                    ewcscat(tString, bStr.c_str());
#endif
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<size>", 6) == 0)
                {
                    i += 6;
                    int size = UIDB::UIDBGetInt("XBoxSaveGameAdditionalBlocksRequired");
                    char sizeStr[16];
                    Sprintf(sizeStr, "%d", size);
                    BString2 bStr;
                    bStr.assignDebug(sizeStr);
                    ewcscat(tString, bStr.c_str());
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<p1_first_name>", 15) == 0)
                {
                    i += 15;
                    unsigned short* name = UIDB::UIDBGetString("Player1FirstName");
                    ewcscat(tString, name);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<p1_last_name>", 14) == 0)
                {
                    i += 14;
                    unsigned short* name = UIDB::UIDBGetString("Player1LastName");
                    ewcscat(tString, name);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<first_name>", 12) == 0)
                {
                    i += 12;
                    unsigned short* name = UIDB::UIDBGetString("Player1FirstName");
                    ewcscat(tString, name);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<last_name>", 11) == 0)
                {
                    i += 11;
                    int playerNum = UIDB::UIDBGetInt("PlayerNumber");
                    unsigned short* name;
                    if (playerNum == 0)
                    {
                        name = UIDB::UIDBGetString("Player1LastName");
                    }
                    else
                    {
                        // POTENTIAL RETAIL BUG: no such record, returns NULL
                        name = UIDB::UIDBGetString("Player2LastName");
                    }
                    ewcscat(tString, name);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<kb_first_name>", 15) == 0)
                {
                    i += 15;
                    unsigned short* name = K2YTarget::GetCurrentEntry();
                    ewcscat(tString, name);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<kb_last_name>", 14) == 0)
                {
                    i += 14;
                    unsigned short* name = UIDB::UIDBGetString("Player1LastName");
                    ewcscat(tString, name);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<kb_current>", 12) == 0)
                {
                    i += 12;
                    unsigned short* name = K2YTarget::GetCurrentEntry();
                    ewcscat(tString, name);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<motive_name>", 13) == 0)
                {
                    i += 13;
                    unsigned short* name = UIDB::UIDBGetString("Motive_Name");
                    ewcscat(tString, name);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<hour>", 6) == 0)
                {
                    i += 6;
                    int hours = UIDB::UIDBGetInt("hours");
                    char convertStr[16];
                    Sprintf(convertStr, "%d", hours);
                    BString2 bStr;
                    bStr.assignDebug(convertStr);
                    ewcscat(tString, bStr.c_str());
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<hours24>", 9) == 0)
                {
                    i += 9;
                    int hours = UIDB::UIDBGetInt("hours24");
                    char convertStr[16];
                    Sprintf(convertStr, "%02d", hours);
                    BString2 bStr;
                    bStr.assignDebug(convertStr);
                    ewcscat(tString, bStr.c_str());
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<minutes>", 9) == 0)
                {
                    i += 9;
                    int mins = UIDB::UIDBGetInt("mins");
                    char convertStr[16];
                    Sprintf(convertStr, "%02d", mins);
                    BString2 bStr;
                    bStr.assignDebug(convertStr);
                    ewcscat(tString, bStr.c_str());
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<seconds>", 9) == 0)
                {
                    i += 9;
                    int secs = UIDB::UIDBGetInt("secs");
                    char convertStr[16];
                    Sprintf(convertStr, "%02d", secs);
                    BString2 bStr;
                    bStr.assignDebug(convertStr);
                    ewcscat(tString, bStr.c_str());
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<meridian>", 10) == 0)
                {
                    i += 10;
                    unsigned short* meridian = UIDB::UIDBGetString("meridian");
                    ewcscat(tString, meridian);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<dayofweek>", 11) == 0)
                {
                    i += 11;
                    unsigned short* dayofweek = UIDB::UIDBGetString("dayofweek");
                    ewcscat(tString, dayofweek);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<unlock_aspiration_points>", 26) == 0)
                {
                    const unsigned short* pReplacement = UIDB::UIDBGetString("unlock_aspiration_points");
                    i += 26;
                    ewcscat(tString, pReplacement);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<custom_subst_1>", 14) == 0)
                {
                    // POTENTIAL RETAIL BUG: should be 16
                    i += 14;
                    unsigned short* name = UIDB::UIDBGetString("Custom_Subst_1");
                    ewcscat(tString, name);
                    t = ewcslen(tString);
                    rc = true;
                }
                else if (ewcsncmp(&szString[i], (const unsigned short*)L"<custom_subst_2>", 14) == 0)
                {
                    // POTENTIAL RETAIL BUG: should be 16
                    i += 14;
                    unsigned short* name = UIDB::UIDBGetString("Custom_Subst_2");
                    ewcscat(tString, name);
                    t = ewcslen(tString);
                    rc = true;
                }
                else
                {
                    tString[t++] = szString[i++];
                    tString[t] = 0;
                }
            }
            else if (szString[i] == 0)
            {
                tString[t++] = szString[i++];
                done = true;
            }
            else
            {
                tString[t++] = szString[i++];
                tString[t] = 0;
            }
        } while (!done && i < len);

        if (rc)
        {
            ewcscpy(szString, tString);
            len = ewcslen(szString);
        }

        MainHeap()->Free(tString);
    }
    return rc;
}

bool UIQDTarget::UIQDReplaceTag(unsigned short* szString,
                                const unsigned short* szTag,
                                const unsigned short* szReplacement)
{
    if (!ewcschr(szString, szTag[0]))
    {
        return false;
    }

    bool rc = false;
    int tagLength = ewcslen(szTag);
    unsigned short* tString = (unsigned short*)MainHeap()->MallocWrapper(kLocalizableStringSize * sizeof(*tString), 0);
    tString[0] = 0;

    int t = 0;
    int i = 0;
    while (szString[i])
    {
        if (szString[i] == L'<' && ewcsncmp(&szString[i], szTag, tagLength) == 0)
        {
            E_ASSERT(t + ewcslen(szReplacement) < kLocalizableStringSize);
            i += tagLength;
            ewcscpy(&tString[t], szReplacement);
            t += ewcslen(szReplacement);
            rc = true;
        }
        else
        {
            tString[t++] = szString[i++];
            tString[t] = 0;
        }
    }

    if (rc)
    {
        ewcscpy(szString, tString);
    }

    MainHeap()->Free(tString);
    return rc;
}
