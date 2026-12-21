#include "target/game/plumbbobowner.h"
#include "target/game/plumbbob.h"

inline PlumbBob* PlumbBobOwner::GetPlumbBob() { return PlumbBob::Instance(this); }

void PlumbBobOwner::GrabPlumbBob(PlumbBobOwner* me) const
{
    PlumbBobOwner* owner = PlumbBob::GetCreateOwner();
    if (owner != me)
    {
        PlumbBob::Instance(owner);
        PlumbBob::SetOwner(me);
    }
}
