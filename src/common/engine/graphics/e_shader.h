#ifndef COMMON_ENGINE_GRAPHICS_E_SHADER_H
#define COMMON_ENGINE_GRAPHICS_E_SHADER_H

#include <stddef.h>
#include "common/engine/graphics/e_shaderdef.h"
#include "common/engine/graphics/e_graphics_enums.h"
#include "common/base/core/e_linkedlist.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/graphics/eshaderupdate.h"

class DepthFade;
struct EMaterial;
class EMat4;
class EMutex;
class ERC;
struct EShaderDef;
struct EShaderUpdate;
class ETexture;

class EGraphics;
class EShader
{
public:
    virtual ~EShader();
    static void DirtyShader() { m_gLastShaderSet = NULL; }
    void* operator new(size_t size) { return _shaderman.Alloc(size, 16); }
    void* operator new(size_t, void* p) { return p; }
    void operator delete(void* p) { _shaderman.Free(p); }
    virtual void Select(ERC*, unsigned int) {}
    virtual void SelectForShadowMask(ERC* prc);
    virtual bool Create(EShaderDef& sd);
    virtual void SetSurfaceProperty(unsigned int flags) { m_sd.shaderFlags |= flags; }
    virtual void SetSortOffset(short p0) { m_sd.sortOffset = p0; }
    virtual void ClearSurfaceProperty(unsigned int flags) { m_sd.shaderFlags &= ~flags; }
    virtual void SetTexture(ETexture* pTexture, int pass) { m_sd.rp[pass].pTexture = pTexture; }
    virtual void SetMultiTexture(ETexture* pTexture, int index) { m_sd.rp[0].ppTextureList[index] = pTexture; }
    virtual void Validate();
    virtual void SetAlternateShader(EShader*) {}
    EMaterial* GetMaterial() const { return (EMaterial*)&m_sd.mat; }
    const EShaderDef* GetShaderDef() const { return &m_sd; }
    unsigned int GetNumRenderPasses() const { return m_sd.nRenderPasses; }
    bool IsAlphaShader() const { return m_sd.IsAlphaShader(); }
    const char* GetName() const { return "Shader"; }
    virtual void SetAlphaTestThreshold(float threshold, int pass) { m_sd.rp[pass].alphaTestThreshold = threshold; }
    virtual void UpdateMaterialCoefficients() {}
    virtual void Update(float deltaTime);
    virtual EShader* Clone();
    EShader();
    void AddToUpdateList();
    void RemoveFromUpdateList();
    static void UpdateAll(float deltaTime);
    void ChangeMaterial(EMaterial& mat);
    bool HasAlphaTest() const;
    ETexture* GetTexture(int i) const;
    bool ReplaceTexture(ETexture* pOldTexture, ETexture* pNewTexture);
    void GetTextureTransform(int pass, EMat4& mTransform) const;
    void SetAlpha(float alpha);
    static void SetShadowAlpha(float alpha);
    void ClearZTest();

    static EShader* m_gLastShaderSet;
    static TLinkedList<EShaderUpdate, offsetof(EShaderUpdate, pLast), offsetof(EShaderUpdate, pNext)> m_updateList;
    static EMutex m_updateListMutex;

protected:
    EShaderDef m_sd;
    unsigned int m_validsig;

    friend class ENgcRC;
    friend class ESubModelShader;
    friend class ENgcRenderer;

    EShaderUpdate* m_pUpdate;
    unsigned char m_textureIdx;
    unsigned char m_textureSeqIdx;
    unsigned short m_framesElapsedSinceLastTextureChange;

private:
    friend class EGraphics;
    friend class ERShader;
};

extern DepthFade g_depthFade;

#endif
