#include "target/game/cas/simtexturepart.h"
#include "target/game/cas/simmodel.h"
#include "target/game/cas/casutils.h"
#include "target/game/cas/cassimdescription.h"
#include "common/engine/manager/e_textureman.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/engine/graphics/e_texturedef.h"

static const unsigned int kFirstTextureDuplicateIndex = 2;
static const unsigned int kTextureDuplicateIndexLimit = 100;

SimTexturePart::SimTexturePart() : m_pSimModel(NULL), m_pTexture(NULL)
{
    m_nQuadrantNumber = Sim::kSIMPARTS_MAP_UL;
    m_bHighRes = true;
}

SimTexturePart::~SimTexturePart() { Deallocate(); }

void SimTexturePart::Init(SimModelTSC6* pSimModel, Sim::eSimPartsMapLocation nQuadrantNumber, const char* szName)
{
    if (!pSimModel)
    {
        return;
    }

    m_pSimModel = pSimModel;
    m_strQuadrantName = szName;
    m_nQuadrantNumber = nQuadrantNumber;
}

void SimTexturePart::GetSkinTextureDef(ETextureDef& td, bool bHighRes)
{
    td.xsize =
        (bHighRes ? gSimPartsMapSizeMultiplier_CAS : gSimPartsMapSizeMultiplier_Game) * SimModelTSC6::kSimPartsMapSize;
    td.ysize =
        (bHighRes ? gSimPartsMapSizeMultiplier_CAS : gSimPartsMapSizeMultiplier_Game) * SimModelTSC6::kSimPartsMapSize;
    td.bitsPerImagePixel = 8;
    td.paletteSize = 256;
#if defined(EA_PLATFORM_REVOLUTION)
    td.imageFormat = E_TEX_NGC_C8_32;
    td.flags = (td.flags | E_TEXDEF_SWIZZLED) & ~E_TEXDEF_TILE_MASK;
#else
    td.imageFormat = E_TEX_IMAGE_PAL;
    td.flags |= E_TEXDEF_KEEP_COPY;
#endif
    td.paletteFormat = E_TEX_PALETTE_RGBA;
    td.bitsPerPaletteEntry = 32;
}

void SimTexturePart::Create(const char* szBaseName, bool bHighRes)
{
    Deallocate();

    ETextureDef td;
    GetSkinTextureDef(td, bHighRes);

    m_bHighRes = bHighRes;
    m_strBaseName = szBaseName;

    CasSimDescription& simDesc = m_pSimModel->GetSimDescriptionRef();
    unsigned int nResID = simDesc.GetCompositeTextureID(szBaseName, (Sim::eSimPartsMapLocation)m_nQuadrantNumber);
    m_strCompositeTextureName =
        simDesc.GetCompositeTextureName(szBaseName, (Sim::eSimPartsMapLocation)m_nQuadrantNumber);

    if (_textureman.IsLoaded(nResID))
    {
        unsigned int nResIDDuplicateIndex = kFirstTextureDuplicateIndex;
        EString strNewName(szBaseName);
        unsigned int nFreeUnreferencedResourcesCount = 0;

        do
        {
            if (nResIDDuplicateIndex >= kTextureDuplicateIndexLimit)
            {
                if (nFreeUnreferencedResourcesCount >= 1)
                {
                    nFreeUnreferencedResourcesCount++;
                    break;
                }

                _textureman.FreeUnreferencedResources();
                nFreeUnreferencedResourcesCount++;
                nResIDDuplicateIndex = kFirstTextureDuplicateIndex;
            }

            strNewName.Format("%s%i", szBaseName, nResIDDuplicateIndex++);
            nResID = simDesc.GetCompositeTextureID(strNewName.c_str(), (Sim::eSimPartsMapLocation)m_nQuadrantNumber);
        } while (_textureman.IsLoaded(nResID));

        if (nFreeUnreferencedResourcesCount > 1)
        {
            return;
        }

        m_strCompositeTextureName =
            simDesc.GetCompositeTextureName(strNewName.c_str(), (Sim::eSimPartsMapLocation)m_nQuadrantNumber);
    }

    td.name = m_strCompositeTextureName.c_str();
    ETexture* pTexture = _pGfx->CreateTexture(td);
    if (!pTexture)
    {
        return;
    }

    m_pTexture = new ERTexture();
    if (m_pTexture == NULL)
    {
        GFX_SAFE_DESTROY(pTexture);
        return;
    }

    m_pTexture->Attach(pTexture);
    m_pTexture->SetResSize(td.xsize * td.ysize * (td.bitsPerImagePixel / 8) +
                           td.paletteSize * (td.bitsPerPaletteEntry / 8));

    _textureman.AddResource(m_pTexture, nResID);
}

void SimTexturePart::Composite()
{
    SkinCompositor skinCompositor;
    if (m_pSimModel->GetSimDescriptionRef().GetFlag(kCharacterFlagPrecompositedSkin))
    {
        unsigned int nResID = CasUtils::GetGameStateTextureID(m_strCompositeTextureName.c_str(), !m_bHighRes);
        if (skinCompositor.CreateSkinQuadrantPrecomposited(m_pTexture, nResID, m_bHighRes))
        {
            return;
        }
    }

    if (m_bHighRes)
    {
        skinCompositor.CreateSkinQuadrantHiRes(m_pTexture, m_nQuadrantNumber, m_pSimModel->GetSimDescriptionRef());
    }
    else
    {
        skinCompositor.CreateSkinQuadrantLoRes(m_pTexture, m_nQuadrantNumber, m_pSimModel->GetSimDescriptionRef());
    }
}

void SimTexturePart::Deallocate()
{
    if (m_pTexture)
    {
        _textureman.DelRef(m_pTexture, EResourceManager::DISABLE_CACHING);
        m_pTexture = NULL;
    }
}

ERTexture* SimTexturePart::SwapChangingData(ERTexture* pNew)
{
    ERTexture* pOldTexture = m_pTexture;
    m_pTexture = pNew;
    return pOldTexture;
}
