#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_DISPLAY_APTCONTROL_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_DISPLAY_APTCONTROL_H


#include "target/external/apt/source/Apt/aptcontrolplaceobject2.h"
#include "target/external/apt/source/Apt/aptcontrolremoveobject2.h"
#include "target/external/apt/source/Apt/aptactionblock.h"

struct AptControlDoAction
{ AptActionBlock actions; };

struct AptControlDoInitAction
{
    int nSpriteID;
    AptActionBlock actions;
};

struct AptControlFrameLabel
{ char* szLabel; };

struct AptControlBackgroundColour
{ unsigned int nColour; };

struct AptControlSound
{ int nID; };

enum AptControlType
{
    AptControlType_DoAction = 1,
    AptControlType_FrameLabel = 2,
    AptControlType_PlaceObject2 = 3,
    AptControlType_RemoveObject2 = 4,
    AptControlType_BackgroundColour = 5,
    AptControlType_StartSound = 6,
    AptControlType_StartSoundStream = 7,
    AptControlType_DoInitAction = 8
};

struct AptControl
{
    AptControlType eType;

    union
    {
        AptControlDoAction action;
        AptControlDoInitAction initAction;
        AptControlFrameLabel frameLabel;
        AptControlPlaceObject2 placeObject2;
        AptControlRemoveObject2 removeObject2;
        AptControlBackgroundColour backgroundColour;
        AptControlSound startSound;
        AptControlSound startSoundStream;
    };
};

#endif
