#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTFRAME_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTFRAME_H


struct AptControl;

struct AptFrame
{
    int nControls;
    AptControl** apControls;
};

#endif
