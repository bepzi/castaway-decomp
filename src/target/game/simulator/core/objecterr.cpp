#include "target/game/simulator/core/object.h"

void cXObject::Error(short)
{
    SetMiscFlag(kMF_HasError, true);
    fModule->SetSimFlag(GetID(), ObjectModule::kSF_HasError, true);
}

void cXObject::HandleError()
{
    if (!GetMiscFlag(kMF_HasError))
    {
        return;
    }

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

void cXObject::ClearErrorFlags()
{
    SetMiscFlag(kMF_HasError, false);
    fModule->SetSimFlag(GetID(), ObjectModule::kSF_HasError, false);
}

void cXObject::GetErrorText(StringBuffer& text)
{
    StackElem* elem = GetCurElem();
    Behavior* behavior = elem ? elem->fBehavior : NULL;
    if (!behavior)
    {
        return;
    }

    StackString<64> name;
    text.copy(GetSelector()->GetName());
    text.appendChar(':');
    elem->GetBehaviorFileName(name);
    text.append(name, -1);
    text.appendChar(':');
    if (behavior->GetTreeName(elem->GetTreeID(), name))
    {
        text.append(name, -1);
    }
    text.appendChar(':');
    text.appendNum(elem->fNodeNum);
    text.appendChar(':');
    text.appendNum(GetError());
}
