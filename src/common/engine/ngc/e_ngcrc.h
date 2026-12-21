#ifndef COMMON_ENGINE_NGC_E_NGCRC_H
#define COMMON_ENGINE_NGC_E_NGCRC_H

#include "common/engine/ngc/e_ngcgraphics.h"
#include "common/engine/ngc/e_ngcrenderer.h"
#include "common/base/core/e_rect.h"
#include "common/engine/graphics/e_graphics_enums.h"
#include "common/engine/graphics/e_rc_enums.h"
#include "common/engine/graphics/e_rc.h"

class EDL;
struct EGEVert;
struct ELights;
class EMat4;
struct EMaterial;
class ENgcShader;
class ERenderSurface;
class ETexture;
class EVec2;
class EVec4;
struct EViewport;

class ENgcRC : public ERC
{
public:
    virtual ~ENgcRC();
    virtual void TriStrip(const EGEVert* verts, int nVerts);
    virtual void TriStrip(int nVerts,
                          const float* xyzs,
                          const float* texcoords,
                          const unsigned char* colors,
                          const signed char* normals,
                          const unsigned char* weights,
                          short** pCallDL,
                          bool dualTexcoords);
    virtual void TriStripRef(int nVerts,
                             const float* xyzs,
                             const float* texcoords,
                             const unsigned char* colors,
                             const signed char* normals,
                             const unsigned char* weights,
                             short** pCallDL,
                             bool dualTexcoords);
    virtual void QuadList(int nVerts,
                          const float* xyzs,
                          const float* texcoords,
                          const unsigned char* colors,
                          const signed char* normals,
                          const short* const* pCallDL,
                          bool dualTexcoords);
    virtual void LineList(const EGEVert* verts, int nVerts);
    virtual void SpriteList(int nVerts,
                            const float* xyzs,
                            const float* texcoords,
                            const unsigned char* colors,
                            const signed char* normals,
                            const unsigned char* weights);
    virtual void DisplayList(EDL* pDL);
    virtual void Viewport(EViewport* pViewport);
    virtual void ClipRect(const TRect<float>& rect);
    virtual void Scissor(TRect<float>* pRect);
    virtual void ModelMatrixList(const EMat4* matrixList, int matrixCount);
    virtual void ModelMatrixIndex(int matrixNum, int listIndex);
    virtual void ModelMatrices(const EMat4* matrices, int matrixCount);
    virtual void ViewMatrix(const EMat4* pMatrix, int, float);
    virtual void ProjectionMatrix(const EMat4* pMatrix);
    virtual void WindowMatrix(const EMat4* pMatrix);
    virtual void EnvironmentMap(bool enable, bool useNormals, int renderPass);
    virtual void TextureMatrix(const EMat4* pmTexture,
                               ETCTransformSource source,
                               bool useLookAt,
                               bool perspectiveDivide,
                               int renderPass);
    virtual void Texture(ETexture* pTexture, int stage);
    virtual void EnableGeometryModes(unsigned int modeFlags);
    virtual void DisableGeometryModes(unsigned int modeFlags);
    virtual void SetGeometryModes(unsigned int modeFlags);
    virtual void EnableRasterModes(unsigned int modeFlags, int renderPass);
    virtual void DisableRasterModes(unsigned int modeFlags, int renderPass);
    virtual void SetRasterModes(unsigned int modeFlags, int renderPass);
    virtual void SaveState();
    virtual void RestoreState();
    virtual void Lights(ELights* pLights);
    virtual void Material(EMaterial* pMaterial);
    virtual void VertexMorphWeightsList(float* weights);
    virtual void Rect(const EVec2& v0, const EVec2& v1, const EVec2& v2, const EVec2& v3, const EVec4& color, float z);
    virtual void RectList(int count, float* rects, const EVec4& color, float z);
    virtual void RectListRot(int count, float* rects, const EVec4& color, float z);
    virtual void DirectRect(const EVec2& vPos, const EVec2& vScale, const EVec4& vColor, float depth);
    virtual void SetMipMap(float, int);
    virtual void RecalcMatrices(int pos, int count);
    virtual void ZTest(bool enable, int method, int write, int renderPass);
    virtual void AlphaTest(bool enable, int method, float threshold, int renderPass);
    virtual void Stencil(int write, int test, int value);
    virtual void RenderSurface(ERenderSurface* pSurface, int which);
    virtual void Debug(unsigned int, unsigned int);
    virtual void SetCombineMode(int mode, int pass);
    virtual void SetBlendMode(int a, int b, int c, int d, float fix, int pass);
    virtual void ZClear(float xUpperLeft, float yUpperLeft, float xLowerRight, float yLowerRight, float zval);
    virtual void SetAlpha(float alpha);
    virtual void SetFogValues(float density, const EVec4& color);
    virtual void ParticleListInfo(EGEParticleListInfo*);
    virtual void* ParticleListBegin(unsigned int iParticles, unsigned int iParticleType);
    virtual void ParticleListEnd(unsigned int iParticles);
    virtual void SetVertexMorphingOnOrOff(bool on);
    virtual void Init(RCMode mode);
    virtual void EndCommand();
    virtual void GeometrySetup();
    virtual void TriStrip(int nIndices,
                          int nVerts,
                          const unsigned short* indices,
                          const float* xyzs,
                          const float* texcoords,
                          const unsigned char* colors,
                          const signed char* normals,
                          const unsigned char* weights);
    virtual void TriStripRef(int nIndices,
                             int nVerts,
                             const unsigned short* indices,
                             const float* xyzs,
                             const float* texcoords,
                             const unsigned char* colors,
                             const signed char* normals,
                             const unsigned char* weights);
    virtual void TriStrip(int nIndices,
                          int nVerts,
                          const unsigned short* indices,
                          const short* xyzs,
                          const short* texcoords,
                          const unsigned char* colors,
                          const signed char* normals,
                          unsigned char numWeightMatrices,
                          const unsigned char* weights,
                          short** pCallDL);
    virtual void TriStripRef(int nIndices,
                             int nVerts,
                             const unsigned short* indices,
                             const short* xyzs,
                             const short* texcoords,
                             const unsigned char* colors,
                             const signed char* normals,
                             unsigned char numWeightMatrices,
                             const unsigned char* weights,
                             short** pCallDL);
    virtual void TriStripDL(const unsigned char* dl,
                            int size,
                            int nVerts,
                            const float* xyzs,
                            const float* texcoords,
                            const unsigned char* colors,
                            const signed char* normals);
    virtual void TriStripDLRef(const unsigned char* dl,
                               int size,
                               int nVerts,
                               const float* xyzs,
                               const float* texcoords,
                               const unsigned char* colors,
                               const signed char* normals,
                               bool dualTexCoords);
    virtual void TriStripDL(const unsigned char* dl,
                            int size,
                            int nVerts,
                            const short* xyzs,
                            const short* texcoords,
                            const unsigned char* colors,
                            const signed char* normals);
    virtual void TriStripDLRef(const unsigned char* dl,
                               int size,
                               int nVerts,
                               const short* xyzs,
                               const short* texcoords,
                               const unsigned char* colors,
                               const signed char* normals,
                               bool dualTexCoords,
                               bool vertexIntensity);
    virtual void TriList(int nVerts,
                         const short* xyzs,
                         const short* texcoords,
                         const unsigned char* colors,
                         const signed char* normals,
                         const unsigned char* weights,
                         bool dualTexCoords);
    virtual void
    TriList(int, const float*, const float*, const unsigned char*, const signed char*, const unsigned char*, bool);
    virtual void ScreenTriList(int, const float*, const float*, const unsigned char*);
    virtual void TextureCacheInvalidate();
    virtual void ReadMetrics();
    virtual void Shader(ENgcShader* pShader, unsigned int overrideColor);
    virtual void ScrambleRect(const EVec2& ul, const EVec2& lr, float z);
    virtual void VertexMorphAndSyncCache(int nVerts, const short* xyzs, short** morphDeltas);
    virtual void VertexMorphAndSyncCacheEnd();
    ENgcRC();
    void TriStripRefNumWeights(int nVerts,
                               const short* xyzs,
                               const short* texcoords,
                               const unsigned char* colors,
                               const signed char* normals,
                               unsigned char numWeightMatrices,
                               const unsigned char* weights,
                               short** pCallDL,
                               bool dualTexcoords);
};

#endif
