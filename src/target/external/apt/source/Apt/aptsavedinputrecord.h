#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTSAVEDINPUTRECORD_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTSAVEDINPUTRECORD_H

enum AptSavedInputMarker
{
    AptSavedInputMarker_ScreenGrab = 3,
    AptSavedInputMarker_Checkpoint = 6,
    AptSavedInputMarker_CustomMessage = 7
};

struct AptSavedInputRecord
{ unsigned int nTick; };

struct AptSavedInputRecordInput : public AptSavedInputRecord
{ unsigned int nInput; };

#endif
