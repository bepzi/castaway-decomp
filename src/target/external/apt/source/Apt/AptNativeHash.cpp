#include "target/external/apt/source/Apt/AptNativeHash.h"
#include "common/base/e_standard_macros.h"
#include <string.h>
#include "target/external/apt/source/Apt/AptSpriteMembers.h"
#include "target/external/apt/source/Apt/_Apt_enums.h"
#include "target/external/apt/source/Apt/string/StringPool.inl"
#include "target/external/apt/source/Apt/string/EAString.inl"

static const int aSpriteGperfToActionFlag[19] = { AptEventFlag_Data,
                                                  AptEventFlag_DragOut,
                                                  AptEventFlag_DragOver,
                                                  AptEventFlag_EnterFrame,
                                                  AptEventFlag_KeyDown,
                                                  AptEventFlag_KeyUp,
                                                  -1,
                                                  AptEventFlag_Load,
                                                  AptEventFlag_MouseDown,
                                                  AptEventFlag_MouseMove,
                                                  AptEventFlag_MouseUp,
                                                  AptEventFlag_Press,
                                                  AptEventFlag_Release,
                                                  AptEventFlag_ReleaseOutside,
                                                  AptEventFlag_RollOut,
                                                  AptEventFlag_RollOver,
                                                  -1,
                                                  AptEventFlag_Unload,
                                                  AptEventFlag_MouseWheel };

AptNativeHash::AptNativeHash(int nSize)
{
    mnTotalSize = nSize;
    mpData = NULL;
    mp__proto__ = NULL;
    mpPrototype = NULL;
    nEventHandlers = 0;
    if (nSize & (nSize - 1))
    {
        int NextHighestPowerOfTwo = 1;
        while (NextHighestPowerOfTwo < nSize)
        {
            NextHighestPowerOfTwo <<= 1;
        }
        mnTotalSize = NextHighestPowerOfTwo;
    }
}

AptNativeHash::~AptNativeHash()
{
    if (mpData)
    {
        for (int i = 0; i < mnTotalSize; i++)
        {
            if (mpData[i].Key.IsValid())
            {
                if (mpData[i].mValue)
                {
                    mpData[i].mValue = NULL;
                }
                mpData[i].Key.Invalidate();
            }
        }
        gpNonGCPoolManager->Deallocate(mpData, mnTotalSize * sizeof(AptHashItem));
        mpData = NULL;
    }
}

void AptNativeHash::DestroyGCPointers()
{
    UnsetPrototype();
    Unset__Proto__();
    if (!IsEmpty())
    {
        for (int i = 0; i < mnTotalSize; i++)
        {
            if (mpData[i].mValue)
            {
                mpData[i].mValue->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(132));
                mpData[i].mValue = NULL;
            }
        }
        nEventHandlers = 0;
    }
}

void AptNativeHash::Set(const EAStringC* const pKey, AptValue* const pValue)
{
    if (!pValue)
    {
        Unset(pKey);
        return;
    }
    if (pKey->IsEmpty())
    {
        return;
    }
    unsigned int h = pKey->UpdateHashValue();
    if (h == 0x699 && pKey->EqualNoCase(*StringPool::GetString(SC_prototype)))
    {
        SetPrototype(pValue);
        return;
    }
    if (h == 0x6BBD && pKey->EqualNoCase(*StringPool::GetString(SC___proto__)))
    {
        Set__Proto__(pValue);
        return;
    }
    if (IsEmpty())
    {
        FirstAllocation();
    }
    HashSet(pKey, pValue);
}

void AptNativeHash::Unset(const EAStringC* const pKey)
{
    if (pKey->IsEmpty())
    {
        return;
    }
    unsigned int h = pKey->UpdateHashValue();
    if (!IsEmpty())
    {
        AptHashItem* pHashItem = HashFindKey(pKey);
        if (pHashItem)
        {
            pHashItem->Key.Clear();
            UnsetAt(pHashItem);
            return;
        }
    }
    if (h == 0x699 && pKey->EqualNoCase(*StringPool::GetString(SC_prototype)))
    {
        UnsetPrototype();
        return;
    }
    if (h == 0x6BBD && pKey->EqualNoCase(*StringPool::GetString(SC___proto__)))
    {
        Unset__Proto__();
    }
}

AptValue* AptNativeHash::Lookup(const EAStringC* const pKey) const
{
    unsigned int h = pKey->UpdateHashValue();
    if (!IsEmpty())
    {
        AptHashItem* pItem = HashFindKey(pKey);
        if (pItem)
        {
            return pItem->mValue;
        }
    }
    if (h == 0x699 && pKey->EqualNoCase(*StringPool::GetString(SC_prototype)))
    {
        return mpPrototype;
    }
    if (h == 0x6BBD && pKey->EqualNoCase(*StringPool::GetString(SC___proto__)))
    {
        return mp__proto__;
    }
    return NULL;
}

AptHashItem* AptNativeHash::GetFirstItem()
{
    if (IsEmpty())
    {
        return NULL;
    }
    for (int i = 0; i < mnTotalSize; i++)
    {
        if (mpData[i].Key.IsValid() && !mpData[i].Key.IsEmpty())
        {
            return &mpData[i];
        }
    }
    return NULL;
}

AptHashItem* AptNativeHash::GetNextItem(AptHashItem* pItem)
{
    if (IsEmpty())
    {
        return NULL;
    }
    while (++pItem < &mpData[mnTotalSize])
    {
        if (pItem->Key.IsValid() && !pItem->Key.IsEmpty())
        {
            return pItem;
        }
    }
    return NULL;
}

void AptNativeHash::FirstAllocation()
{
    mpData = (AptHashItem*)gpNonGCPoolManager->Allocate(mnTotalSize * sizeof(*mpData));
    memset(mpData, 0, mnTotalSize * sizeof(*mpData));
}

void AptNativeHash::Expand()
{
    AptNativeHash TempHash(mnTotalSize * 2);
    EAStringC* pKey;
    TempHash.FirstAllocation();
    for (int i = 0; i < mnTotalSize; i++)
    {
        pKey = &mpData[i].Key;
        if (pKey->IsValid())
        {
            if (!pKey->IsEmpty())
            {
                TempHash.HashSet(pKey, mpData[i].mValue);
            }
        }
    }
    AptHashItem* pOldItems = mpData;
    mpData = TempHash.mpData;
    TempHash.mpData = pOldItems;
    int iTemp = TempHash.mnTotalSize;
    TempHash.mnTotalSize = mnTotalSize;
    mnTotalSize = iTemp;
    TempHash.DestroyGCPointers();
}

void AptNativeHash::HashSet(const EAStringC* const pKey, AptValue* const pValue)
{
    int nBoundMin;
    int nBoundMax;
    int nFirstFit = -1;
    unsigned int h = pKey->GetHashValue() & (mnTotalSize - 1);
    int i;
    if (!mpData[h].Key.IsValid())
    {
        mpData[h].Key.Validate(*pKey);
        OverwriteAt(h, pValue);
        return;
    }
    if (mpData[h].Key.IsEmpty())
    {
        nFirstFit = h;
    }
    else if (mpData[h].Key.EqualNoCaseHash(*pKey))
    {
        SetAt(h, pValue);
        return;
    }
    nBoundMin = h - 8;
    if (nBoundMin < 0)
    {
        nBoundMin = 0;
        nBoundMax = 16;
        if (mnTotalSize <= 16)
        {
            nBoundMax = mnTotalSize - 1;
        }
    }
    else
    {
        nBoundMax = h + 8;
        if (nBoundMax > mnTotalSize - 1)
        {
            nBoundMax = mnTotalSize - 1;
            nBoundMin = nBoundMax - 16;
            if (nBoundMin < 0)
            {
                nBoundMin = 0;
            }
        }
    }
    int nCurrentH = h;
    i = nBoundMax - h;
    while (i--)
    {
        nCurrentH++;
        if (!mpData[nCurrentH].Key.IsValid())
        {
            mpData[nCurrentH].Key.Validate(*pKey);
            OverwriteAt(nCurrentH, pValue);
            return;
        }
        if (mpData[nCurrentH].Key.IsEmpty())
        {
            if (nFirstFit == -1)
            {
                nFirstFit = nCurrentH;
            }
        }
        else if (mpData[nCurrentH].Key.EqualNoCaseHash(*pKey))
        {
            SetAt(nCurrentH, pValue);
            return;
        }
    }
    nCurrentH = h;
    i = h - nBoundMin;
    while (i--)
    {
        nCurrentH--;
        if (!mpData[nCurrentH].Key.IsValid())
        {
            mpData[nCurrentH].Key.Validate(*pKey);
            OverwriteAt(nCurrentH, pValue);
            return;
        }
        if (mpData[nCurrentH].Key.IsEmpty())
        {
            if (nFirstFit == -1)
            {
                nFirstFit = nCurrentH;
            }
        }
        else if (mpData[nCurrentH].Key.EqualNoCaseHash(*pKey))
        {
            SetAt(nCurrentH, pValue);
            return;
        }
    }
    if (nFirstFit == -1)
    {
        Expand();
        HashSet(pKey, pValue);
        return;
    }
    mpData[nFirstFit].Key = *pKey;
    OverwriteAt(nFirstFit, pValue);
}

AptHashItem* AptNativeHash::HashFindKey(const EAStringC* pKey) const
{
    int nBoundMin;
    int nBoundMax;
    unsigned int h = pKey->GetHashValue() & (mnTotalSize - 1);
    int i;
    if (!mpData[h].Key.IsValid())
    {
        return NULL;
    }
    if (!mpData[h].Key.IsEmpty())
    {
        if (mpData[h].Key.EqualNoCaseHash(*pKey))
        {
            return &mpData[h];
        }
    }
    nBoundMin = h - 8;
    if (nBoundMin < 0)
    {
        nBoundMin = 0;
        nBoundMax = 16;
        if (mnTotalSize <= 16)
        {
            nBoundMax = mnTotalSize - 1;
        }
    }
    else
    {
        nBoundMax = h + 8;
        if (nBoundMax > mnTotalSize - 1)
        {
            nBoundMax = mnTotalSize - 1;
            nBoundMin = nBoundMax - 16;
            if (nBoundMin < 0)
            {
                nBoundMin = 0;
            }
        }
    }
    int nCurrentH = h;
    i = nBoundMax - h;
    while (i--)
    {
        nCurrentH++;
        if (!mpData[nCurrentH].Key.IsValid())
        {
            return NULL;
        }
        if (!mpData[nCurrentH].Key.IsEmpty())
        {
            if (mpData[nCurrentH].Key.EqualNoCaseHash(*pKey))
            {
                return &mpData[nCurrentH];
            }
        }
    }
    nCurrentH = h;
    i = h - nBoundMin;
    while (i--)
    {
        nCurrentH--;
        if (!mpData[nCurrentH].Key.IsValid())
        {
            return NULL;
        }
        if (!mpData[nCurrentH].Key.IsEmpty())
        {
            if (mpData[nCurrentH].Key.EqualNoCaseHash(*pKey))
            {
                return &mpData[nCurrentH];
            }
        }
    }
    return NULL;
}

void AptNativeHash::UpdateObjectMethods(AptValue* pObject, const EAStringC* pVar, int bRemove)
{
    if (pObject->isCIH(false))
        return;
    SpriteMembers* pProp = SpriteMembersIndex::in_word_set(pVar->c_str(), pVar->Size());
    if (pProp)
    {
        if (pProp->nIndex >= 200)
        {
            int nFlag = aSpriteGperfToActionFlag[pProp->nIndex - 200];
            if (nFlag != -1)
            {
                if (bRemove)
                    RemoveEventHandler(nFlag);
                else
                    SetEventHandler(nFlag);
            }
        }
    }
}

void AptNativeHash::RegisterReferences(const AptValue* pFromRef) const
{
    if (mp__proto__)
    {
        AptValue::sReferenceRegistrationCb((AptValue*)pFromRef, mp__proto__,
                                           (char*)(const char*)*StringPool::GetString(SC___proto__));
    }
    if (mpPrototype)
    {
        AptValue::sReferenceRegistrationCb((AptValue*)pFromRef, mpPrototype,
                                           (char*)(const char*)*StringPool::GetString(SC_prototype));
    }
    if (!IsEmpty())
    {
        for (int i = 0; i < mnTotalSize; i++)
        {
            if (mpData[i].mValue)
            {
                AptValue::sReferenceRegistrationCb((AptValue*)pFromRef, mpData[i].mValue, mpData[i].Key.c_str());
            }
        }
    }
}
