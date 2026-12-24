#include "target/game/animation/animatorfactory.h"
#include "target/game/animation/sanimator2.h"
#include "target/game/animation/chimp_animator.h"
#include "target/game/animation/boar_animator.h"
#include "target/game/animation/adult_sim_animator.h"

AnimatorFactory* AnimatorFactory::s_pSingleton = NULL;

AnimatorFactory::AnimatorFactory() {}

AnimatorFactory::~AnimatorFactory() {}

SAnimator2* AnimatorFactory::CreateAnimator(AnimatorFactory::AnimatorType type)
{
    SAnimator2* anim = NULL;
    switch (type)
    {
        case kAnimatorAdultMale:
            anim = new AdultMaleSimAnimator();
            break;
        case kAnimatorAdultFemale:
            anim = new AdultFemaleSimAnimator();
            break;
        case kAnimatorChimp:
            anim = new ChimpAnimator();
            break;
        case kAnimatorBoar:
            anim = new BoarAnimator();
            break;
    }

    return anim;
}

AnimatorFactory* AnimatorFactory::GetSingleton()
{
    if (s_pSingleton == NULL)
    {
        s_pSingleton = new AnimatorFactory();
    }
    return s_pSingleton;
}
