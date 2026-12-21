#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTCONTROLPLACEOBJECT2_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTCONTROLPLACEOBJECT2_H


#include "target/external/apt/source/Apt/aptmatrix.h"
#include "target/external/apt/source/Apt/aptncxform.h"

struct AptEventActionSet;

enum AptPlaceObjectFlags
{
    AptPlaceObjectFlag_None = 0,
    AptPlaceObjectFlag_Move = 1,
    AptPlaceObjectFlag_Character = 2,
    AptPlaceObjectFlag_Matrix = 4,
    AptPlaceObjectFlag_CXForm = 8,
    AptPlaceObjectFlag_Ratio = 16,
    AptPlaceObjectFlag_Name = 32,
    AptPlaceObjectFlag_DefineClip = 64,
    AptPlaceObjectFlag_Actions = 128
};

struct AptControlPlaceObject2
{
    AptPlaceObjectFlags eFlags;
    int nDepth;
    int nCharacterID;
    AptMatrix matrix;
    AptnCXForm ncxform;
    float fRatio;
    char* szName;
    int nClipDepth;
    AptEventActionSet* pActions;
};

#endif
