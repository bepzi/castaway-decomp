#include "target/game/simrenderer.h"
#include "target/game/cas/simmodel.h"
#include "target/game/cas/casutils.h"
#include "target/game/level/e_istaticmodel.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/graphics/e_rc.h"

void SimRenderer::Render(ERC* prc,
                         SimModelTSC6* pSimModel,
                         const EAnimController& animController,
                         EShader* pShader,
                         const EMat4* animNodes,
                         unsigned int numAnimNodes,
                         bool morphHead,
                         bool bRenderBody,
                         bool)
{
    if (pShader)
    {
        pShader->Select(prc, 0);
    }
    MorphParts(pSimModel, morphHead);
    prc->ModelMatrixList(animNodes, numAnimNodes);
    animController.SetVertexMorphWeights(prc);
    for (unsigned int index = 0; index < pSimModel->GetNumRenderableBodyParts(); index++)
    {
        Character::eBodyPart renderBodyPart = pSimModel->GetBodyPartInRenderOrder(index);
        EIStaticModel* pModelPart = pSimModel->GetModelPart(renderBodyPart);
        if (pModelPart && bRenderBody)
        {
            pModelPart->DrawImmediate(prc, NULL);
        }
    }
}

void SimRenderer::Render(ERC* prc,
                         SimModelTSC6* pSimModel,
                         const EIStaticModel** pRenderableModels,
                         const EAnimController& animController,
                         EShader* pShader,
                         const EMat4* animNodes,
                         unsigned int numAnimNodes)
{
    Character::eBodyPart renderBodyPart;
    if (pShader)
    {
        pShader->Select(prc, 0);
    }
    MorphParts(pSimModel, true);
    prc->ModelMatrixList(animNodes, numAnimNodes);
    animController.SetVertexMorphWeights(prc);
    for (unsigned int index = 0; index < pSimModel->GetNumRenderableBodyParts(); index++)
    {
        renderBodyPart = pSimModel->GetBodyPartInRenderOrder(index);
        unsigned char bodyPartIndex = CasUtils::GetBodyPartIndex(renderBodyPart);
        if (pRenderableModels[bodyPartIndex] &&
            pRenderableModels[bodyPartIndex] == pSimModel->GetModelPart(renderBodyPart))
        {
            pSimModel->GetModelPart(renderBodyPart)->DrawImmediate(prc, NULL);
        }
    }
}

void SimRenderer::RenderNoShader(ERC* prc,
                                 SimModelTSC6* pSimModel,
                                 const EAnimController& animController,
                                 EShader* pShader,
                                 EMat4* animNodes,
                                 unsigned int numAnimNodes,
                                 bool morphHead)
{
    Character::eBodyPart renderBodyPart;
    if (pShader)
    {
        pShader->Select(prc, 0);
    }
    MorphParts(pSimModel, morphHead);
    prc->ModelMatrixList(animNodes, numAnimNodes);
    animController.SetVertexMorphWeights(prc);
    for (unsigned int index = 0; index < pSimModel->GetNumRenderableBodyParts(); index++)
    {
        renderBodyPart = pSimModel->GetBodyPartInRenderOrder(index);
        if (pSimModel->GetModelPart(renderBodyPart))
        {
            pSimModel->GetModelPart(renderBodyPart)->DrawImmediateNoShader(prc, NULL);
        }
    }
}

void SimRenderer::MorphParts(SimModelTSC6* pSimModel, bool morphHead)
{
    for (unsigned int bodyPart = pSimModel->GetBodyPartStart(); bodyPart < pSimModel->GetBodyPartEnd(); bodyPart++)
    {
        Character::eBodyPart bp = (Character::eBodyPart)bodyPart;
        if (pSimModel->GetModelPart(bp))
        {
            if (pSimModel->GetModelPart(bp)->GetModel())
            {
                if (!pSimModel->BodyPartCanBeMorphedByMorphTargets(bp) || morphHead)
                {
                    pSimModel->GetModelPart(bp)->GetModel()->ResetStripsMorph();
                    pSimModel->GetModelPart(bp)->GetModel()->ApplyLatticesToStripsMorph();
                    pSimModel->GetModelPart(bp)->GetModel()->ApplyMorphTargetsToStripsMorph();
                    pSimModel->GetModelPart(bp)->GetModel()->BuildDisplayListStripsMorph();
                }
            }
        }
    }
}
