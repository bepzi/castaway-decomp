#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTMOVIE_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTMOVIE_H


class AptCIH;
struct AptConstFile;
struct AptDisplayList;
struct AptFrame;
class AptNativeHash;
class AptPseudoDisplayList;
class EAStringC;

struct AptMovie
{
    void resolve(unsigned char* pBase, AptConstFile* aConstantFile, int* pnCurrentConstantIndex);
    void unresolve(unsigned char* pBase, int* pnCurrentConstantIndex);
    void DoTemporaryFrameControls(AptPseudoDisplayList* pPseudoDisplayList, int nFrame);
    void doFrameControls(AptDisplayList* pDisplayList, AptCIH* pInst, int nFrame);
    void runFrameActions(AptCIH* pInst, int nFrame);
    void queueFrameActions(AptCIH* pInst, int nFrame);
    int labelToFrame(const EAStringC* pLabel);

    int nFrames;
    AptFrame* aFrames;
    AptNativeHash* phLabels;
};

#endif
