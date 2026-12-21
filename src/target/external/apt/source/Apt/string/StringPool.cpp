#include "target/external/apt/source/Apt/AptCIH.h"
#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/AptObject/AptScriptFunction.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/include/apt/AptValue/AptString.h"
#include "target/external/apt/source/Apt/AptValue/AptValueVector.inl"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"
#include "target/external/apt/source/Apt/string/StringPool.inl"
#include "target/external/apt/source/Apt/AptActionInterpreter.inl"
#include "target/external/apt/source/Apt/string/EAString.inl"

EAStringC StringPool::saConstant[SC_LAST];
AptString** StringPool::spPool;
int StringPool::spPoolSize;
AptString* StringPool::spFirstFree;

void StringPool::Initialize(int iSize)
{
    for (int i = 0; i < SC_LAST; i++)
    {
        if (!saConstant[i].IsValid())
        {
            saConstant[i].Validate();
        }
    }
    saConstant[SC___proto__] = EAStringC("__proto__");
    saConstant[SC__alpha] = EAStringC("_alpha");
    saConstant[SC__currentframe] = EAStringC("_currentframe");
    saConstant[SC__down] = EAStringC("_down");
    saConstant[SC__droptarget] = EAStringC("_droptarget");
    saConstant[SC__focusrect] = EAStringC("_focusrect");
    saConstant[SC__framesloaded] = EAStringC("_framesloaded");
    saConstant[SC__global] = EAStringC("_global");
    saConstant[SC__height] = EAStringC("_height");
    saConstant[SC__highquality] = EAStringC("_highquality");
    saConstant[SC__left] = EAStringC("_left");
    saConstant[SC__name] = EAStringC("_name");
    saConstant[SC__quality] = EAStringC("_quality");
    saConstant[SC__right] = EAStringC("_right");
    saConstant[SC__rotation] = EAStringC("_rotation");
    saConstant[SC__soundbuftime] = EAStringC("_soundbuftime");
    saConstant[SC__target] = EAStringC("_target");
    saConstant[SC__totalframes] = EAStringC("_totalframes");
    saConstant[SC__type] = EAStringC("_type");
    saConstant[SC__up] = EAStringC("_up");
    saConstant[SC__url] = EAStringC("_url");
    saConstant[SC__visible] = EAStringC("_visible");
    saConstant[SC__width] = EAStringC("_width");
    saConstant[SC__x] = EAStringC("_x");
    saConstant[SC__xmouse] = EAStringC("_xmouse");
    saConstant[SC__xscale] = EAStringC("_xscale");
    saConstant[SC__y] = EAStringC("_y");
    saConstant[SC__ymouse] = EAStringC("_ymouse");
    saConstant[SC__yscale] = EAStringC("_yscale");
    saConstant[SC_aa] = EAStringC("aa");
    saConstant[SC_ab] = EAStringC("ab");
    saConstant[SC_abs] = EAStringC("abs");
    saConstant[SC_acos] = EAStringC("acos");
    saConstant[SC_Array] = EAStringC("Array");
    saConstant[SC_asin] = EAStringC("asin");
    saConstant[SC_atan] = EAStringC("atan");
    saConstant[SC_atan2] = EAStringC("atan2");
    saConstant[SC_ba] = EAStringC("ba");
    saConstant[SC_bb] = EAStringC("bb");
    saConstant[SC_Boolean] = EAStringC("boolean");
    saConstant[SC_ceil] = EAStringC("ceil");
    saConstant[SC_center] = EAStringC("center");
    saConstant[SC_charAt] = EAStringC("charAt");
    saConstant[SC_charCodeAt] = EAStringC("charCodeAt");
    saConstant[SC_Color] = EAStringC("Color");
    saConstant[SC_concat] = EAStringC("concat");
    saConstant[SC_contentType] = EAStringC("contentType");
    saConstant[SC_controller] = EAStringC("controller");
    saConstant[SC_cos] = EAStringC("cos");
    saConstant[SC_Date] = EAStringC("Date");
    saConstant[SC_Error] = EAStringC("Error");
    saConstant[SC_exp] = EAStringC("exp");
    saConstant[SC_false] = EAStringC("false");
    saConstant[SC_floor] = EAStringC("floor");
    saConstant[SC_fromCharCode] = EAStringC("fromCharCode");
    saConstant[SC_Function] = EAStringC("function");
    saConstant[SC_fXAxisValue] = EAStringC("fXAxisValue");
    saConstant[SC_fYAxisValue] = EAStringC("fYAxisValue");
    saConstant[SC_ga] = EAStringC("ga");
    saConstant[SC_gb] = EAStringC("gb");
    saConstant[SC_getBytesLoaded] = EAStringC("getBytesLoaded");
    saConstant[SC_getBytesTotal] = EAStringC("getBytesTotal");
    saConstant[SC_getDate] = EAStringC("getDate");
    saConstant[SC_getDay] = EAStringC("getDay");
    saConstant[SC_getFullYear] = EAStringC("getFullYear");
    saConstant[SC_getHours] = EAStringC("getHours");
    saConstant[SC_getMilliseconds] = EAStringC("getMilliseconds");
    saConstant[SC_getMinutes] = EAStringC("getMinutes");
    saConstant[SC_getMonth] = EAStringC("getMonth");
    saConstant[SC_getRGB] = EAStringC("getRGB");
    saConstant[SC_getSeconds] = EAStringC("getSeconds");
    saConstant[SC_getTime] = EAStringC("getTime");
    saConstant[SC_getTimezoneOffset] = EAStringC("getTimezoneOffset");
    saConstant[SC_getTransform] = EAStringC("getTransform");
    saConstant[SC_getUTCDate] = EAStringC("getUTCDate");
    saConstant[SC_getUTCDay] = EAStringC("getUTCDay");
    saConstant[SC_getUTCFullYear] = EAStringC("getUTCFullYear");
    saConstant[SC_getUTCHours] = EAStringC("getUTCHours");
    saConstant[SC_getUTCMilliseconds] = EAStringC("getUTCMilliseconds");
    saConstant[SC_getUTCMinutes] = EAStringC("getUTCMinutes");
    saConstant[SC_getUTCMonth] = EAStringC("getUTCMonth");
    saConstant[SC_getUTCSeconds] = EAStringC("getUTCSeconds");
    saConstant[SC_getYear] = EAStringC("getYear");
    saConstant[SC_indexOf] = EAStringC("indexOf");
    saConstant[SC_join] = EAStringC("join");
    saConstant[SC_lastIndexOf] = EAStringC("lastIndexOf");
    saConstant[SC_left] = EAStringC("left");
    saConstant[SC_length] = EAStringC("length");
    saConstant[SC_load] = EAStringC("load");
    saConstant[SC_loaded] = EAStringC("loaded");
    saConstant[SC_LoadVars] = EAStringC("LoadVars");
    saConstant[SC_log] = EAStringC("log");
    saConstant[SC_max] = EAStringC("max");
    saConstant[SC_min] = EAStringC("min");
    saConstant[SC_MovieClip] = EAStringC("movieclip");
    saConstant[SC_NodeName] = EAStringC("NodeName");
    saConstant[SC_NodeValue] = EAStringC("NodeValue");
    saConstant[SC_none] = EAStringC("none");
    saConstant[SC_null] = EAStringC("null");
    saConstant[SC_Number] = EAStringC("number");
    saConstant[SC_Object] = EAStringC("object");
    saConstant[SC_onData] = EAStringC("onData");
    saConstant[SC_onDragOut] = EAStringC("onDragOut");
    saConstant[SC_onDragOver] = EAStringC("onDragOver");
    saConstant[SC_onEnterFrame] = EAStringC("onEnterFrame");
    saConstant[SC_onKeyDown] = EAStringC("onKeyDown");
    saConstant[SC_onKeyUp] = EAStringC("onKeyUp");
    saConstant[SC_onLoad] = EAStringC("onLoad");
    saConstant[SC_onMouseDown] = EAStringC("onMouseDown");
    saConstant[SC_onMouseMove] = EAStringC("onMouseMove");
    saConstant[SC_onMouseUp] = EAStringC("onMouseUp");
    saConstant[SC_onMouseWheel] = EAStringC("onMouseWheel");
    saConstant[SC_onPress] = EAStringC("onPress");
    saConstant[SC_onRelease] = EAStringC("onRelease");
    saConstant[SC_onReleaseOutside] = EAStringC("onReleaseOutside");
    saConstant[SC_onRollOut] = EAStringC("onRollOut");
    saConstant[SC_onRollOver] = EAStringC("onRollOver");
    saConstant[SC_onUnload] = EAStringC("onUnload");
    saConstant[SC_pop] = EAStringC("pop");
    saConstant[SC_pow] = EAStringC("pow");
    saConstant[SC_prototype] = EAStringC("prototype");
    saConstant[SC_push] = EAStringC("push");
    saConstant[SC_ra] = EAStringC("ra");
    saConstant[SC_random] = EAStringC("random");
    saConstant[SC_rb] = EAStringC("rb");
    saConstant[SC_reverse] = EAStringC("reverse");
    saConstant[SC_right] = EAStringC("right");
    saConstant[SC_round] = EAStringC("round");
    saConstant[SC_send] = EAStringC("send");
    saConstant[SC_sendAndLoad] = EAStringC("sendAndLoad");
    saConstant[SC_setDate] = EAStringC("setDate");
    saConstant[SC_setFullYear] = EAStringC("setFullYear");
    saConstant[SC_setHours] = EAStringC("setHours");
    saConstant[SC_setMilliseconds] = EAStringC("setMilliseconds");
    saConstant[SC_setMinutes] = EAStringC("setMinutes");
    saConstant[SC_setMonth] = EAStringC("setMonth");
    saConstant[SC_setRGB] = EAStringC("setRGB");
    saConstant[SC_setSeconds] = EAStringC("setSeconds");
    saConstant[SC_setTime] = EAStringC("setTime");
    saConstant[SC_setTransform] = EAStringC("setTransform");
    saConstant[SC_setUTCDate] = EAStringC("setUTCDate");
    saConstant[SC_setUTCFullYear] = EAStringC("setUTCFullYear");
    saConstant[SC_setUTCHours] = EAStringC("setUTCHours");
    saConstant[SC_setUTCMilliseconds] = EAStringC("setUTCMilliseconds");
    saConstant[SC_setUTCMinutes] = EAStringC("setUTCMinutes");
    saConstant[SC_setUTCMonth] = EAStringC("setUTCMonth");
    saConstant[SC_setUTCSeconds] = EAStringC("setUTCSeconds");
    saConstant[SC_setYear] = EAStringC("setYear");
    saConstant[SC_shift] = EAStringC("shift");
    saConstant[SC_sin] = EAStringC("sin");
    saConstant[SC_slice] = EAStringC("slice");
    saConstant[SC_sort] = EAStringC("sort");
    saConstant[SC_sortOn] = EAStringC("sortOn");
    saConstant[SC_Sound] = EAStringC("Sound");
    saConstant[SC_splice] = EAStringC("splice");
    saConstant[SC_split] = EAStringC("split");
    saConstant[SC_sqrt] = EAStringC("sqrt");
    saConstant[SC_String] = EAStringC("string");
    saConstant[SC_substr] = EAStringC("substr");
    saConstant[SC_substring] = EAStringC("substring");
    saConstant[SC_super] = EAStringC("super");
    saConstant[SC_tan] = EAStringC("tan");
    saConstant[SC_target] = EAStringC("target");
    saConstant[SC_TextFormat] = EAStringC("TextFormat");
    saConstant[SC_this] = EAStringC("this");
    saConstant[SC_toLowerCase] = EAStringC("toLowerCase");
    saConstant[SC_toString] = EAStringC("toString");
    saConstant[SC_toUpperCase] = EAStringC("toUpperCase");
    saConstant[SC_true] = EAStringC("true");
    saConstant[SC_Undefined] = EAStringC("undefined");
    saConstant[SC_undefKey] = EAStringC("undefKey");
    saConstant[SC_unshift] = EAStringC("unshift");
    saConstant[SC_UTC] = EAStringC("UTC");
    saConstant[SC_xMax] = EAStringC("xMax");
    saConstant[SC_xMin] = EAStringC("xMin");
    saConstant[SC_XML] = EAStringC("XML");
    saConstant[SC_yMax] = EAStringC("yMax");
    saConstant[SC_yMin] = EAStringC("yMin");
    spPool = (AptString**)gpNonGCPoolManager->Allocate(iSize * sizeof(*spPool));
    memset(spPool, 0, iSize * sizeof(*spPool));
    spPoolSize = iSize;
}

void StringPool::Teardown()
{
    int i;
    for (i = 0; i < spPoolSize; i++)
    {
        AptString* pString;
        AptString* pNextString;
        bool bRemoved = false;
        pString = spPool[i];
        if (pString)
        {
            bRemoved = true;
            while (pString)
            {
                pNextString = pString->GetNext();
                pString->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(311));
                pString = pNextString;
            }
        }
        if (bRemoved)
        {
            gpValuesToRelease->ReleaseValues();
        }
    }
    gpNonGCPoolManager->Deallocate(spPool, spPoolSize * 4);
    spPoolSize = 0;
    for (i = 0; i < SC_LAST; i++)
    {
        saConstant[i].Clear();
    }
}

AptString* StringPool::GetFromPool(const char* const pText)
{
    const unsigned short uHash = EAStringC::CalculateHashValue(pText);
    const unsigned short uIndex = uHash % spPoolSize;
    AptString* pString = spPool[uIndex];
    while (pString)
    {
        EAStringC* pNativeString = pString->GetInternalString();
        if (uHash == pNativeString->GetHashValue())
        {
            if (pNativeString->Equal(pText))
            {
                const unsigned int iCurrentGCRoot = pString->getGCRoot();
                if (iCurrentGCRoot != 0x3F)
                {
                    pString->incGCRoot();
                }
                return pString;
            }
        }
        pString = pString->GetNext();
    }
    pString = AptString::Create();
    pString->str = EAStringC(pText);
    pString->str.CalculateHashValue();
    pString->SetNext(spPool[uIndex]);
    spPool[uIndex] = pString;
    pString->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(464));
    pString->incGCRoot();
    return pString;
}

void StringPool::RemoveFromPool(AptString* const pString)
{
    const unsigned int iCurrentGCRoot = pString->getGCRoot();
    if (iCurrentGCRoot != 0x3F)
    {
        pString->decGCRoot();
        if (iCurrentGCRoot == 1)
        {
            const unsigned short uHash = pString->str.GetHashValue() % spPoolSize;
            AptString* pLocalString = spPool[uHash];
            if (pLocalString == pString)
            {
                spPool[uHash] = pString->GetNext();
                pString->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(583));
                return;
            }
            while (pLocalString->GetNext() != pString)
            {
                pLocalString = pLocalString->GetNext();
            }
            pLocalString->SetNext(pString->GetNext());
            pString->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(594));
        }
    }
}

void StringPool::ClearTemporaryPool()
{
    AptString* pString = spFirstFree;
    while (pString)
    {
        AptString* pNext = pString->mpNext;
        pString->DestroyGCPointers();
        delete spFirstFree;
        spFirstFree = pNext;
        pString = pNext;
    }
}
