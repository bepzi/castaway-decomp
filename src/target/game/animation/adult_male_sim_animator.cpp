#include "target/game/animation/adult_male_sim_animator.h"
#include "common/base/core/e_vec3.h"

#include "target/game/animation/adult_sim_animator.h"
#include "common/engine/graphics/e_animcontroller.h"

EVec3 AdultMaleSimAnimator::s_BoneTranslationData[kNumBoneTranslations];
unsigned int AdultMaleSimAnimator::s_BoneTranslationIds[kNumBoneTranslations];

AdultMaleSimAnimator::AdultMaleSimAnimator() {}

AdultMaleSimAnimator::~AdultMaleSimAnimator() {}

bool AdultMaleSimAnimator::Initialize(cXPerson* person)
{
    AdultSimAnimator::Initialize(person);
    UpdateTranslationBones(GetAnimController(), true);
    return true;
}

void AdultMaleSimAnimator::CreateBoneTranslationTable()
{
    s_BoneTranslationIds[0] = kAdultNode_Face_Eye_L;
    s_BoneTranslationIds[1] = kAdultNode_Face_Eye_R;
    s_BoneTranslationIds[2] = kAdultNode_Face_Eyelid_Lower_L;
    s_BoneTranslationIds[3] = kAdultNode_Face_Eyelid_Lower_R;
    s_BoneTranslationIds[4] = kAdultNode_Face_Eyelid_Upper_L;
    s_BoneTranslationIds[5] = kAdultNode_Face_Eyelid_Upper_R;

    s_BoneTranslationData[0] = EVec3(0.0f, 0.0f, 0.005f);
    s_BoneTranslationData[1] = EVec3(0.0f, 0.0f, 0.005f);
    s_BoneTranslationData[2] = EVec3(0.0f, 0.0f, 0.005f);
    s_BoneTranslationData[3] = EVec3(0.0f, 0.0f, 0.005f);
    s_BoneTranslationData[4] = EVec3(0.0f, 0.0f, 0.005f);
    s_BoneTranslationData[5] = EVec3(0.0f, 0.0f, 0.005f);
}

void AdultMaleSimAnimator::UpdateTranslationBones(EAnimController& ac, bool enable)
{
    if (enable)
    {
        for (unsigned int i = 0; i < kNumBoneTranslations; i++)
        {
            EVec3* pTranslation = &s_BoneTranslationData[i];
            ac.AddBoneConstantTranslations(s_BoneTranslationIds[i], pTranslation);
        }
    }
    else
    {
        ac.RemoveTranslatableBones();
    }
    ac.UpdateEnableBoneTranslationFlag();
}
