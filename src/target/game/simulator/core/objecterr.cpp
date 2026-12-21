#include "target/game/simulator/core/object.h"

void cXObject::Error(short)
{
    SetMiscFlag(kMF_HasError, true);
    fModule->SetSimFlag(GetID(), ObjectModule::kSF_HasError, true);
}

void cXObject::HandleError()
{
    if (GetMiscFlag(kMF_HasError))
    {
        if (GetError() == kTreeErrorNone)
        {
            SetMiscFlag(kMF_HasError, false);
        }
        else
        {
            SetMiscFlag(kMF_HasError, false);
            fModule->CleanupPeople(this);
            Cleanup(NULL);
        }
    }
}
