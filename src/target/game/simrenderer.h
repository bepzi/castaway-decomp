#ifndef TARGET_GAME_SIMRENDERER_H
#define TARGET_GAME_SIMRENDERER_H

class ERC;
class SimModelTSC6;
class EAnimController;
class EShader;
class EMat4;
class EIStaticModel;

class SimRenderer
{
public:
    static void Render(ERC* prc,
                       SimModelTSC6* pSimModel,
                       const EAnimController& animController,
                       EShader* pShader,
                       const EMat4* animNodes,
                       unsigned int numAnimNodes,
                       bool morphHead,
                       bool bRenderBody,
                       bool);
    static void Render(ERC* prc,
                       SimModelTSC6* pSimModel,
                       const EIStaticModel** pRenderableModels,
                       const EAnimController& animController,
                       EShader* pShader,
                       const EMat4* animNodes,
                       unsigned int numAnimNodes);
    static void RenderNoShader(ERC* prc,
                               SimModelTSC6* pSimModel,
                               const EAnimController& animController,
                               EShader* pShader,
                               EMat4* animNodes,
                               unsigned int numAnimNodes,
                               bool morphHead);
    static void MorphParts(SimModelTSC6* pSimModel, bool morphHead);
};

#endif
