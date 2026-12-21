#ifndef TARGET_GAME_PLUMBBOBOWNER_H
#define TARGET_GAME_PLUMBBOBOWNER_H

class PlumbBob;

class PlumbBobOwner
{
public:
    PlumbBob* GetPlumbBob();
    void GrabPlumbBob(PlumbBobOwner* me) const;
};

#endif
