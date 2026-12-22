#include "target/external/apt/source/Apt/AptSoundMembers.h"
#include "target/external/apt/source/Apt/AptObject/AptNativeFunction.h"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptCIH.h"
#include "target/external/apt/source/Apt/AptActionInterpreter.inl"
#include "target/external/apt/source/Apt/aptcharacter.h"
#include "target/external/apt/source/Apt/AptUserFunctions.h"
#include "target/external/apt/source/Apt/string/EAString.inl"

AptNativeFunction* AptSound::psMethod_attachSound;
AptNativeFunction* AptSound::psMethod_start;
AptNativeFunction* AptSound::psMethod_stop;

AptSound::AptSound(AptCIH* pParent) : AptObject(AptVFT_Sound, 8)
{
    zID = NULL;
    pParentAnim = pParent->getSpriteInstBase()->pCharacter->pParentAnim;
    szName = NULL;
}

void AptSound::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_attachSound, SOURCE_LINE(57));
    APT_RELEASE_NATIVE(psMethod_stop, SOURCE_LINE(58));
    APT_RELEASE_NATIVE(psMethod_start, SOURCE_LINE(59));
}

AptValue* AptSound::sMethod_attachSound(AptValue* pThis, int)
{
    if (pThis->isSound())
    {
        AptValue* pName = gAptActionInterpreter.stackAt(0);
        EAStringC sBuf;
        AptSound* pSound = pThis->c_sound();
        AptCharacterAnimation* pAnim = &pSound->pParentAnim->animation;
        pName->toString(sBuf);

        for (int i = 0; i < pAnim->nExports; i++)
        {
            if (!sBuf.EqualNoCase(pAnim->aExports[i].szName))
            {
                continue;
            }

            AptCharacter* pChar = pAnim->apCharacters[pAnim->aExports[i].nID];
            if (pChar->eType == AptCharacterType_Sound)
            {
                pSound->zID = pChar->sound.zID;
                pSound->szName = pAnim->aExports[i].szName;
            }
            break;
        }
    }

    return gpUndefinedValue;
}

AptValue* AptSound::sMethod_start(AptValue* pThis, int)
{
    if (pThis->isSound())
    {
        AptSound* pSound = pThis->c_sound();
        if (pSound->zID)
        {
            gAptFuncs.pfnStartSound(pSound->zID, (char*)pSound->szName);
        }
    }
    return gpUndefinedValue;
}

AptValue* AptSound::sMethod_stop(AptValue* pThis, int)
{
    pThis->isSound();
    return gpUndefinedValue;
}

AptValue* AptSound::objectMemberLookup(AptValue* const pContext, const AptNativeString* const pName) const
{
    SoundMembers* pProp = pContext ? SoundMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case SoundMember_attachSound:
                APT_NATIVE_METHOD(psMethod_attachSound, sMethod_attachSound, SOURCE_LINE(141));
            case SoundMember_start:
                APT_NATIVE_METHOD(psMethod_start, sMethod_start, SOURCE_LINE(146));
            case SoundMember_stop:
                APT_NATIVE_METHOD(psMethod_stop, sMethod_stop, SOURCE_LINE(151));
        }
    }

    return NULL;
}
