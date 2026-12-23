#include "common/engine/resource/e_rsocialanimationset.h"
#include "target/game/animation/sanimator2_enums.h"
#include "target/game/simulator/core/object_enums.h"
#include "target/game/simulator/core/objselector_enums.h"

#include "target/game/simulator/utility/tautoptr.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/animtable.h"
#include "common/engine/manager/e_socialanimationsetman.h"
#include "target/game/simulator/objectdata/resourceids.h"

#include "target/game/simulator/core/xprimitives.h"
#include "target/game/simulator/core/treesim.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/person.h"
#include "target/game/assets/animations.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/core/skilllookup.h"
#include "target/game/esim.h"
TreeReturnCode GetObjectAnimRefPassiveInfluence(cXObject* pObj, int idx, const AnimRef*& skillName);
AnimTable* GetMiscSkillTableForType(PersistentData::tSimType type);

class GlobalSkillTables
{
public:
    static const int kNumMiscTables = PersistentData::kNumSimTypes;
    static const int kNumSexes = 2;

public:
    GlobalSkillTables()
    {
        stdBaseline.CreateInstance();
        stdGender[Sim::kMale].CreateInstance();
        stdGender[Sim::kFemale].CreateInstance();
        stdChimp.CreateInstance();
        stdBoar.CreateInstance();
        legacyPerson.CreateInstance();
        legacyGlobal.CreateInstance();

        for (int i = 0; i < kNumMiscTables; i++)
        {
            misc[i].CreateInstance();
        }
    }

    AUTOPTR<AnimTable> stdBaseline;
    AUTOPTR<AnimTable> stdGender[kNumSexes];
    AUTOPTR<AnimTable> stdChimp;
    AUTOPTR<AnimTable> stdBoar;
    AUTOPTR<AnimTable> legacyPerson;
    AUTOPTR<AnimTable> legacyGlobal;
    AUTOPTR<AnimTable> misc[kNumMiscTables];
};

static GlobalSkillTables* sTables = NULL;
static AnimRef sHackedAnimRef;

static const int kSocialAnimSetStride = 8;

static void ReportMissingAnimation(cXPerson* p, const char*, int)
{
    p->SetError(kTreeErrorMissingAnimation);
    p->Error(kTreeErrorMissingAnimation);
}

static void ReportMissingAnimation(cXObject*, cXPerson* p, AnimTable*, int)
{
    p->SetError(kTreeErrorMissingAnimation);
    p->Error(kTreeErrorMissingAnimation);
}

void InitSkillLookup()
{
    unsigned int fileID = ObjectFolder::GetGlobNamespaceID();
    sTables = new GlobalSkillTables;

    sTables->stdBaseline->Load(fileID, kStdBaselineAnimTableID);
    sTables->stdGender[Sim::kMale]->Load(fileID, kStdMaleAnimTableID);
    sTables->stdGender[Sim::kFemale]->Load(fileID, kStdFemaleAnimTableID);
    sTables->stdChimp->Load(fileID, kStdChimpAnimTableID);
    sTables->stdBoar->Load(fileID, kStdBoarAnimTableID);
    sTables->legacyPerson->Load(fileID, kLegacyPersonAnimTableID);
    sTables->legacyGlobal->Load(fileID, kLegacyGlobalAnimTableID);

    for (signed short i = 0; i < GlobalSkillTables::kNumMiscTables; i++)
    {
        sTables->misc[i]->Load(fileID, i + kMiscAnimTableBaseID);
    }
}

void DestroySkillLookup() { SAFE_DELETE(sTables); }

TreeReturnCode resolveSkillForPassiveInfluence(cXObject* pObj,
                                               StackElem* elem,
                                               const AnimateNewParam* param,
                                               const AnimRef*& theSkill,
                                               bool& scale)
{
    scale = false;
    theSkill = NULL;
    signed short animID = param->animID;
    if (param->GetUsesStackVar())
    {
        animID = elem->GetParams()[animID];
    }

    switch (param->source)
    {
        case kAnimSourceObject:
            if (GetObjectAnimRefPassiveInfluence(pObj, animID, theSkill) == kError)
            {
                return kError;
            }
            break;
        case kAnimSourcePersonStock:
            if (GetPersonStockAnimRef(NULL, animID, theSkill) == kError)
            {
                return kError;
            }
            break;
        case kAnimSourceGlobal:
            if (GetGlobalAnimRef(NULL, animID, theSkill) == kError)
            {
                return kError;
            }
            break;
        case kAnimSourceMisc:
            if (GetMiscAnimRef(NULL, animID, theSkill, scale) == kError)
            {
                return kError;
            }
            break;
    }

    return kTrueComplete;
}

static AnimTable* GetStdPetTable(PersistentData::tSimType type)
{
    switch (type)
    {
        case PersistentData::kCat:
            return NULL;
        case PersistentData::kLargeDog:
            return NULL;
        case PersistentData::kSmallDog:
            return NULL;
        default:
            return NULL;
    }
}

TreeReturnCode GetStdAnimRef(cXPerson* p, StdAnimIdx idx, const AnimRef*& name, bool& scale)
{
    scale = false;
    name = NULL;

    if (p->IsPet())
    {
        AnimTable* table = GetStdPetTable(p->GetSimType());
        if (table)
        {
            name = table->GetEntry(idx);
        }
        if (name == NULL)
        {
            switch (p->GetSimType())
            {
                case PersistentData::kSmallDog:
                    return kFalseComplete;
                case PersistentData::kLargeDog:
                    return kFalseComplete;
                case PersistentData::kCat:
                    return kFalseComplete;
                default:
                    break;
            }
        }
    }

    if (p->IsChimp())
    {
        AnimTable* table = sTables->stdChimp;
        if (table)
        {
            name = table->GetEntry(idx);
            if (name)
            {
                return kTrueComplete;
            }
        }

        sHackedAnimRef.id = kAnimation_s_idle_loop1;
        name = &sHackedAnimRef;
        return kTrueComplete;
    }

    if (p->IsBoar())
    {
        AnimTable* table = sTables->stdBoar;
        if (table)
        {
            name = table->GetEntry(idx);
            if (name)
            {
                return kTrueComplete;
            }
        }

        sHackedAnimRef.id = kAnimation_h_idle_loop1;
        name = &sHackedAnimRef;
        return kTrueComplete;
    }

    if (name == NULL)
    {
        name = sTables->stdGender[p->IsFemale()]->GetEntry(idx);
    }
    if (name == NULL)
    {
        name = sTables->stdBaseline->GetEntry(idx);
    }

    return kTrueComplete;
}

TreeReturnCode GetMiscAnimRef(cXPerson* p, int idx, const AnimRef*& name, bool& scale)
{
    // POTENTIAL RETAIL BUG: p may be NULL
    AnimTable* tableToUse = GetMiscSkillTableForType(p->GetSimType());
    name = NULL;
    if (tableToUse)
    {
        name = tableToUse->GetEntry(idx);
    }

    if (name == NULL && p->IsPet())
    {
        switch (p->GetSimType())
        {
            case PersistentData::kSmallDog:
            {
                AnimTable* table = GetMiscSkillTableForType(PersistentData::kLargeDog);
                if (table)
                {
                    name = table->GetEntry(idx);
                    scale = true;
                    if (name)
                    {
                        return kTrueComplete;
                    }
                }
                break;
            }
            default:
                break;
        }
    }

    if (p && name == NULL)
    {
        ReportMissingAnimation(p, "misc", idx);
        return kError;
    }

    return kTrueComplete;
}

TreeReturnCode GetObjectAnimRef(cXObject* obj, cXPerson* p, int idx, bool useSocial, const AnimRef*& name, bool& scale)
{
    AnimTable* table;
    AnimTable* tableToUse = NULL;
    scale = false;

    if (useSocial && p->GetCurrentAction().GetStackObject() == obj)
    {
        cXObject* animTarget = p->GetCurrentAction().GetIconObject();
        ERSocialAnimationSet* pSAS = NULL;
        if (animTarget && animTarget->IsPerson())
        {
            cXPerson* target = animTarget->GetPerson();
            if (target)
            {
                tableToUse = obj->GetSelector()->GetAnimTable(kSocialAnimTableID);
                if (tableToUse)
                {
                    name = tableToUse->GetEntry(idx);
                    if (name)
                    {
                        pSAS = (ERSocialAnimationSet*)g_socialanimationsetman.GetRef(name->id);
                        if (pSAS)
                        {
                            int size = pSAS->m_animSetIndex.size();
                            int index = p->GetSimType() * kSocialAnimSetStride + target->GetSimType();
                            for (int i = 0; i < size; i++)
                            {
                                if (pSAS->m_animSetIndex[i].m_index == (unsigned char)index)
                                {
                                    name = &pSAS->m_animSetIndex[i].m_animID;
                                    return kTrueComplete;
                                }
                            }
                        }
                    }
                }
            }
        }

        if (pSAS == NULL || name == NULL)
        {
            ReportMissingAnimation(obj, p, tableToUse, idx);
            return kError;
        }
    }

    table = obj->GetSelector()->GetAnimTableForSimType(p->GetSimType());
    name = NULL;
    if (table)
    {
        name = table->GetEntry(idx);
    }

    if (name == NULL)
    {
        switch (p->GetSimType())
        {
            case PersistentData::kSmallDog:
            {
                AnimTable* table2 = obj->GetSelector()->GetAnimTableForSimType(PersistentData::kLargeDog);
                if (table2)
                {
                    name = table2->GetEntry(idx);
                    scale = true;
                    if (name)
                    {
                        return kTrueComplete;
                    }
                }
                break;
            }
            default:
                break;
        }

        AnimTable* semiTable = obj->GetSelector()->GetSemiAnimTableForSimType(p->GetSimType());
        if (semiTable)
        {
            name = semiTable->GetEntry(idx);
            if (name == NULL && p->GetSimType() == PersistentData::kSmallDog)
            {
                semiTable = obj->GetSelector()->GetSemiAnimTableForSimType(PersistentData::kLargeDog);
                if (semiTable)
                {
                    name = semiTable->GetEntry(idx);
                    scale = true;
                    if (name)
                    {
                        return kTrueComplete;
                    }
                }
            }
        }
    }

    if (name == NULL)
    {
        ReportMissingAnimation(obj, p, table, idx);
        return kError;
    }

    return kTrueComplete;
}

TreeReturnCode GetObjectAnimRefPassiveInfluence(cXObject* pObj, int idx, const AnimRef*& skillName)
{
    AnimTable* tableToUse = pObj->GetSelector()->GetAnimTable(kAdultAnimTableID);
    skillName = NULL;
    if (tableToUse)
    {
        skillName = tableToUse->GetEntry(idx);
    }
    if (skillName == NULL)
    {
        return kError;
    }

    return kTrueComplete;
}

TreeReturnCode GetPersonStockAnimRef(cXPerson* p, int idx, const AnimRef*& name)
{
    name = sTables->legacyPerson->GetEntry(idx);
    if (p && name == NULL)
    {
        ReportMissingAnimation(p, "pers", idx);
        return kError;
    }
    return kTrueComplete;
}

TreeReturnCode GetGlobalAnimRef(cXPerson* p, int idx, const AnimRef*& name)
{
    name = sTables->legacyGlobal->GetEntry(idx);
    if (p && name == NULL)
    {
        ReportMissingAnimation(p, "glob", idx);
        return kError;
    }
    return kTrueComplete;
}

AnimTable* GetMiscSkillTableForType(PersistentData::tSimType type)
{
    if (type < 0 || type >= PersistentData::kNumSimTypes)
    {
        return sTables->misc[0];
    }
    return sTables->misc[type];
}
