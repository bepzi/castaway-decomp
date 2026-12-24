#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/_Apt.inl"

EAStringC StringPool::saConstant[SC_LAST];
AptString** StringPool::spPool = NULL;
int StringPool::spPoolSize = 0;
AptString* StringPool::spFirstFree = NULL;

void StringPool::Initialize(int iSize)
{
    for (int i = 0; i < SC_LAST; i++)
    {
        if (!saConstant[i].IsValid())
        {
            saConstant[i].Validate();
        }
    }

    saConstant[SC___proto__] = "__proto__";
    saConstant[SC__alpha] = "_alpha";
    saConstant[SC__currentframe] = "_currentframe";
    saConstant[SC__down] = "_down";
    saConstant[SC__droptarget] = "_droptarget";
    saConstant[SC__focusrect] = "_focusrect";
    saConstant[SC__framesloaded] = "_framesloaded";
    saConstant[SC__global] = "_global";
    saConstant[SC__height] = "_height";
    saConstant[SC__highquality] = "_highquality";
    saConstant[SC__left] = "_left";
    saConstant[SC__name] = "_name";
    saConstant[SC__quality] = "_quality";
    saConstant[SC__right] = "_right";
    saConstant[SC__rotation] = "_rotation";
    saConstant[SC__soundbuftime] = "_soundbuftime";
    saConstant[SC__target] = "_target";
    saConstant[SC__totalframes] = "_totalframes";
    saConstant[SC__type] = "_type";
    saConstant[SC__up] = "_up";
    saConstant[SC__url] = "_url";
    saConstant[SC__visible] = "_visible";
    saConstant[SC__width] = "_width";
    saConstant[SC__x] = "_x";
    saConstant[SC__xmouse] = "_xmouse";
    saConstant[SC__xscale] = "_xscale";
    saConstant[SC__y] = "_y";
    saConstant[SC__ymouse] = "_ymouse";
    saConstant[SC__yscale] = "_yscale";
    saConstant[SC_aa] = "aa";
    saConstant[SC_ab] = "ab";
    saConstant[SC_abs] = "abs";
    saConstant[SC_acos] = "acos";
    saConstant[SC_Array] = "Array";
    saConstant[SC_asin] = "asin";
    saConstant[SC_atan] = "atan";
    saConstant[SC_atan2] = "atan2";
    saConstant[SC_ba] = "ba";
    saConstant[SC_bb] = "bb";
    saConstant[SC_Boolean] = "boolean";
    saConstant[SC_ceil] = "ceil";
    saConstant[SC_center] = "center";
    saConstant[SC_charAt] = "charAt";
    saConstant[SC_charCodeAt] = "charCodeAt";
    saConstant[SC_Color] = "Color";
    saConstant[SC_concat] = "concat";
    saConstant[SC_contentType] = "contentType";
    saConstant[SC_controller] = "controller";
    saConstant[SC_cos] = "cos";
    saConstant[SC_Date] = "Date";
    saConstant[SC_Error] = "Error";
    saConstant[SC_exp] = "exp";
    saConstant[SC_false] = "false";
    saConstant[SC_floor] = "floor";
    saConstant[SC_fromCharCode] = "fromCharCode";
    saConstant[SC_Function] = "function";
    saConstant[SC_fXAxisValue] = "fXAxisValue";
    saConstant[SC_fYAxisValue] = "fYAxisValue";
    saConstant[SC_ga] = "ga";
    saConstant[SC_gb] = "gb";
    saConstant[SC_getBytesLoaded] = "getBytesLoaded";
    saConstant[SC_getBytesTotal] = "getBytesTotal";
    saConstant[SC_getDate] = "getDate";
    saConstant[SC_getDay] = "getDay";
    saConstant[SC_getFullYear] = "getFullYear";
    saConstant[SC_getHours] = "getHours";
    saConstant[SC_getMilliseconds] = "getMilliseconds";
    saConstant[SC_getMinutes] = "getMinutes";
    saConstant[SC_getMonth] = "getMonth";
    saConstant[SC_getRGB] = "getRGB";
    saConstant[SC_getSeconds] = "getSeconds";
    saConstant[SC_getTime] = "getTime";
    saConstant[SC_getTimezoneOffset] = "getTimezoneOffset";
    saConstant[SC_getTransform] = "getTransform";
    saConstant[SC_getUTCDate] = "getUTCDate";
    saConstant[SC_getUTCDay] = "getUTCDay";
    saConstant[SC_getUTCFullYear] = "getUTCFullYear";
    saConstant[SC_getUTCHours] = "getUTCHours";
    saConstant[SC_getUTCMilliseconds] = "getUTCMilliseconds";
    saConstant[SC_getUTCMinutes] = "getUTCMinutes";
    saConstant[SC_getUTCMonth] = "getUTCMonth";
    saConstant[SC_getUTCSeconds] = "getUTCSeconds";
    saConstant[SC_getYear] = "getYear";
    saConstant[SC_indexOf] = "indexOf";
    saConstant[SC_join] = "join";
    saConstant[SC_lastIndexOf] = "lastIndexOf";
    saConstant[SC_left] = "left";
    saConstant[SC_length] = "length";
    saConstant[SC_load] = "load";
    saConstant[SC_loaded] = "loaded";
    saConstant[SC_LoadVars] = "LoadVars";
    saConstant[SC_log] = "log";
    saConstant[SC_max] = "max";
    saConstant[SC_min] = "min";
    saConstant[SC_MovieClip] = "movieclip";
    saConstant[SC_NodeName] = "NodeName";
    saConstant[SC_NodeValue] = "NodeValue";
    saConstant[SC_none] = "none";
    saConstant[SC_null] = "null";
    saConstant[SC_Number] = "number";
    saConstant[SC_Object] = "object";
    saConstant[SC_onData] = "onData";
    saConstant[SC_onDragOut] = "onDragOut";
    saConstant[SC_onDragOver] = "onDragOver";
    saConstant[SC_onEnterFrame] = "onEnterFrame";
    saConstant[SC_onKeyDown] = "onKeyDown";
    saConstant[SC_onKeyUp] = "onKeyUp";
    saConstant[SC_onLoad] = "onLoad";
    saConstant[SC_onMouseDown] = "onMouseDown";
    saConstant[SC_onMouseMove] = "onMouseMove";
    saConstant[SC_onMouseUp] = "onMouseUp";
    saConstant[SC_onMouseWheel] = "onMouseWheel";
    saConstant[SC_onPress] = "onPress";
    saConstant[SC_onRelease] = "onRelease";
    saConstant[SC_onReleaseOutside] = "onReleaseOutside";
    saConstant[SC_onRollOut] = "onRollOut";
    saConstant[SC_onRollOver] = "onRollOver";
    saConstant[SC_onUnload] = "onUnload";
    saConstant[SC_pop] = "pop";
    saConstant[SC_pow] = "pow";
    saConstant[SC_prototype] = "prototype";
    saConstant[SC_push] = "push";
    saConstant[SC_ra] = "ra";
    saConstant[SC_random] = "random";
    saConstant[SC_rb] = "rb";
    saConstant[SC_reverse] = "reverse";
    saConstant[SC_right] = "right";
    saConstant[SC_round] = "round";
    saConstant[SC_send] = "send";
    saConstant[SC_sendAndLoad] = "sendAndLoad";
    saConstant[SC_setDate] = "setDate";
    saConstant[SC_setFullYear] = "setFullYear";
    saConstant[SC_setHours] = "setHours";
    saConstant[SC_setMilliseconds] = "setMilliseconds";
    saConstant[SC_setMinutes] = "setMinutes";
    saConstant[SC_setMonth] = "setMonth";
    saConstant[SC_setRGB] = "setRGB";
    saConstant[SC_setSeconds] = "setSeconds";
    saConstant[SC_setTime] = "setTime";
    saConstant[SC_setTransform] = "setTransform";
    saConstant[SC_setUTCDate] = "setUTCDate";
    saConstant[SC_setUTCFullYear] = "setUTCFullYear";
    saConstant[SC_setUTCHours] = "setUTCHours";
    saConstant[SC_setUTCMilliseconds] = "setUTCMilliseconds";
    saConstant[SC_setUTCMinutes] = "setUTCMinutes";
    saConstant[SC_setUTCMonth] = "setUTCMonth";
    saConstant[SC_setUTCSeconds] = "setUTCSeconds";
    saConstant[SC_setYear] = "setYear";
    saConstant[SC_shift] = "shift";
    saConstant[SC_sin] = "sin";
    saConstant[SC_slice] = "slice";
    saConstant[SC_sort] = "sort";
    saConstant[SC_sortOn] = "sortOn";
    saConstant[SC_Sound] = "Sound";
    saConstant[SC_splice] = "splice";
    saConstant[SC_split] = "split";
    saConstant[SC_sqrt] = "sqrt";
    saConstant[SC_String] = "string";
    saConstant[SC_substr] = "substr";
    saConstant[SC_substring] = "substring";
    saConstant[SC_super] = "super";
    saConstant[SC_tan] = "tan";
    saConstant[SC_target] = "target";
    saConstant[SC_TextFormat] = "TextFormat";
    saConstant[SC_this] = "this";
    saConstant[SC_toLowerCase] = "toLowerCase";
    saConstant[SC_toString] = "toString";
    saConstant[SC_toUpperCase] = "toUpperCase";
    saConstant[SC_true] = "true";
    saConstant[SC_Undefined] = "undefined";
    saConstant[SC_undefKey] = "undefKey";
    saConstant[SC_unshift] = "unshift";
    saConstant[SC_UTC] = "UTC";
    saConstant[SC_xMax] = "xMax";
    saConstant[SC_xMin] = "xMin";
    saConstant[SC_XML] = "XML";
    saConstant[SC_yMax] = "yMax";
    saConstant[SC_yMin] = "yMin";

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
        for (pString = spPool[i]; pString; pString = pNextString)
        {
            pNextString = pString->GetNext();
            pString->Release(APT_SOURCE_LOCATION(311));
            bRemoved = true;
        }

        if (bRemoved)
        {
            gpValuesToRelease->ReleaseValues();
        }
    }

    gpNonGCPoolManager->Deallocate(spPool, spPoolSize * sizeof(*spPool));
    spPoolSize = 0;

    for (i = 0; i < SC_LAST; i++)
    {
        saConstant[i].Clear();
    }
}

void StringPool::MeasureChains()
{
    static int siStringCount;
    static int siLongestChain;

    siStringCount = 0;
    siLongestChain = 0;
    for (int i = 0; i < spPoolSize; i++)
    {
        int iChainLength = 0;
        for (AptString* pString = spPool[i]; pString; pString = pString->GetNext())
        {
            iChainLength++;
        }

        siStringCount += iChainLength;
        if (iChainLength > siLongestChain)
        {
            siLongestChain = iChainLength;
        }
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
        if (pNativeString->GetHashValue() == uHash && pNativeString->Equal(pText))
        {
            const unsigned int iCurrentGCRoot = pString->getGCRoot();
            if (iCurrentGCRoot != AptValue::MAX_GCROOT)
            {
                pString->incGCRoot();
            }
            return pString;
        }
        pString = pString->GetNext();
    }

    pString = AptString::Create();
    pString->str = pText;
    pString->str.CalculateHashValue();
    pString->SetNext(spPool[uIndex]);
    spPool[uIndex] = pString;
    pString->AddRef(APT_SOURCE_LOCATION(464));
    pString->incGCRoot();
    return pString;
}

void StringPool::RemoveFromPool(AptString* const pString)
{
    unsigned int iCurrentGCRoot = pString->getGCRoot();
    if (iCurrentGCRoot == AptValue::MAX_GCROOT)
    {
        return;
    }

    pString->decGCRoot();
    if (iCurrentGCRoot != 1)
    {
        return;
    }

    const unsigned short uHash = pString->str.GetHashValue() % spPoolSize;
    AptString* pLocalString = spPool[uHash];
    if (pLocalString == pString)
    {
        spPool[uHash] = pString->GetNext();
        pString->Release(APT_SOURCE_LOCATION(583));
        return;
    }

    while (pLocalString->GetNext() != pString)
    {
        pLocalString = pLocalString->GetNext();
    }
    pLocalString->SetNext(pString->GetNext());
    pString->Release(APT_SOURCE_LOCATION(594));
}

void StringPool::ClearTemporaryPool()
{
    while (spFirstFree)
    {
        AptString* pNext = spFirstFree->mpNext;
        spFirstFree->DestroyGCPointers();
        delete spFirstFree;
        spFirstFree = pNext;
    }
}
