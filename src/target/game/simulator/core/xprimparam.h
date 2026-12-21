#ifndef TARGET_GAME_SIMULATOR_CORE_XPRIMPARAM_H
#define TARGET_GAME_SIMULATOR_CORE_XPRIMPARAM_H

#include "target/game/simulator/core/expressionparam.h"
#include "target/game/simulator/core/killsoundsparam.h"
#include "target/game/simulator/core/xprimitives.h"
#include "target/game/simulator/objectdata/behaviornode.h"

class XPrimParam
{
public:
    union
    {
        BehaviorNodeParam bparam;
        ExpressionParam expression;
        IdleParam idle;
        IdleForInputParam idleForInput;
        UpdateParam update;
        RandomParam random;
        DistanceToParam distanceTo;
        DirectionToParam directionTo;
        TreeBreakParam treebreak;
        GotoRelativeParam gotoRelative;
        PushActionParam pushAction;
        Find5WorstMotivesParam find5WorstMotives;
        AnimateNewParam animateNew;
        CreateObjectParam createObject;
        PreloadObjectParam preloadObject;
        RelationshipParam relationship;
        FindFunctionalObjectParam findFunctionalObject;
        CallFunctionalTreeParam callFunctionalTree;
        GotoRoutingSlotParam gotoRoutingSlot;
        SnapParam snap;
        SetBalloonParam setBalloon;
        PlaySoundParam playSound;
        KillSoundsParam killSounds;
        LookTowardsParam lookTowards;
        DialogParam dialog;
        GenericSimCallParam genericSimCall;
        SetToNextParam setToNext;
        MakeActionStringParam makeActionString;
        CallNamedTreeParam callNamedTree;
        KillObjectParam killObject;
        BudgetParam budget;
        DropOntoParam dropOnto;
        NotifyStackObjectParam notifyStackObject;
        FindBestActionParam findBestAction;
        GrabParam grab;
        DropParam drop;
        TreeBreakParam treeBreak;
        GosubFoundActionParam gosubFoundAction;
        ChangeSuitParam changeSuit;
        BurnParam burn;
        TutorialParam tutorial;
        Relationship2Param relationship2;
        FindGoodLocationParam findGoodLocation;
        IsPersonInAreaParam isPersonInArea;
        SetMotiveDeltaParam setMotiveDelta;
        TestObjectTypeParam testObjectType;
        UIEffectParam uiEffect;
        UserEventParam userEvent;
        TestInteractingWithParam testInteractingWith;
        SnapToParam snapTo;
        CheckObjectParam checkObject;
        RoomEffectParam roomEffect;
        AnimateObjectParam animateObject;
        CompleteGoalParam completeGoal;
        CameraControlParam cameraControl;
        TwitchOMaticParam twitchOMaticParam;
        ListenForInputParam listenForInputParam;
        HUDCreateParam hudCreateParam;
        HUDAddRemoveItemParam hudAddRemoveItemParam;
        HUDManageParam hudManageParam;
        HUDDataParam hudDataParam;
        ParticleEffectParam particleEffectParam;
        SocialModeParam socialModeParam;
        MemoryParam memoryParam;
        IdleAnimateParam idleAnimateParam;
        PassiveInfluenceParam passiveInfluence;
        WantsAndFearsParam wantsAndFears;
        ChangeWantFearTreeParam changeWFTreeParam;
        CustomUIParam customUIParam;
        LotTransitionParam lotTransitionParam;
        FamilyInventoryParam familyInventoryParam;
        FollowSimsParam followSims;
        SnapObjectParam snapObjectParam;
        SyncAudioParam syncAudioParam;
        NotifyPlansParam notifyPlansParam;
        ManageClothingParam manageClothingParam;
    };
};

#endif
