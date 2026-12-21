#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTSAVEDINPUTRECORD_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTSAVEDINPUTRECORD_H

struct AptSavedInputRecord
{ unsigned int nTick; };

struct AptSavedInputRecordInput : public AptSavedInputRecord
{ unsigned int nInput; };

#endif
