#ifndef TARGET_GAME_ANIMATION_ADULT_MALE_SIM_ANIMATOR_H
#define TARGET_GAME_ANIMATION_ADULT_MALE_SIM_ANIMATOR_H

#include "common/base/core/e_vec3.h"
#include "target/game/animation/adult_sim_animator.h"
#include "common/engine/graphics/e_animcontroller.h"

class EAnimController;
class EVec3;
class cXPerson;


class AdultMaleSimAnimator : public AdultSimAnimator
{
public:
    static const size_t kNumBoneTranslations = 6;

public:
    virtual ~AdultMaleSimAnimator();
    virtual bool Initialize(cXPerson* person);
    AdultMaleSimAnimator();
    static void CreateBoneTranslationTable();
    static void UpdateTranslationBones(EAnimController& ac, bool enable);

    static EVec3 s_BoneTranslationData[kNumBoneTranslations];
    static unsigned int s_BoneTranslationIds[kNumBoneTranslations];
};

#endif
