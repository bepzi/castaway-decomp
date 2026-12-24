#ifndef ANIMATORFACTORY_H
#define ANIMATORFACTORY_H

class SAnimator2;

class AnimatorFactory
{
public:
    enum AnimatorType
    {
        kAnimatorAdultMale = 0,
        kAnimatorAdultFemale = 1,
        kAnimatorChimp = 5,
        kAnimatorBoar = 6
    };

public:
    AnimatorFactory();
    ~AnimatorFactory();
    SAnimator2* CreateAnimator(AnimatorFactory::AnimatorType type);
    static AnimatorFactory* GetSingleton();

    static AnimatorFactory* s_pSingleton;
};

#endif
