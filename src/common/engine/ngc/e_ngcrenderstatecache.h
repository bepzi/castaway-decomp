#ifndef COMMON_ENGINE_NGC_E_NGCRENDERSTATECACHE_H
#define COMMON_ENGINE_NGC_E_NGCRENDERSTATECACHE_H

#include <revolution/GX/GXTypes.h>
#include <revolution/GX/GXLight.h>

enum ENgcRSProjectionType
{
    E_NGCRS_PROJRECT = 0,
    E_NGCRS_PROJSCREEN = 1,
    E_NGCRS_PROJNORMAL = 2
};

enum ENgcRSModified
{
    E_NGCRS_MODIFIED_VTXDESC = 1 << 0,
    E_NGCRS_MODIFIED_MODELMATRIX = 1 << 1,
    E_NGCRS_MODIFIED_VIEWMATRIX = 1 << 2,
    E_NGCRS_MODIFIED_TEXTUREMATRIX = 1 << 3,
    E_NGCRS_MODIFIED_TEXTUREPTMATRIX = 1 << 4,
    E_NGCRS_MODIFIED_PROJECTION = 1 << 5,
    E_NGCRS_MODIFIED_PIXELMODE = 1 << 6,
    E_NGCRS_MODIFIED_TEV = 1 << 7,
    E_NGCRS_MODIFIED_LIGHTING = 1 << 8,
    E_NGCRS_MODIFIED_VIEWPORT = 1 << 9,
    E_NGCRS_MODIFIED_SCISSOR = 1 << 10,
    E_NGCRS_MODIFIED_ANY = 1 << 31
};

static const unsigned int E_NGCRS_MODIFIED_ALL = 0xFFFFFFFF;
static const unsigned int E_NGCRS_TEVMODIFIED_STAGE_MASK = 0xFFFF;
static const unsigned int E_NGCRS_TEVMODIFIED_SWAPMODE = 1 << 16;

enum ENgcRSLightModified
{
    E_NGCRS_LIGHTMODIFIED_AMBIENT = 1 << 15,
    E_NGCRS_LIGHTMODIFIED_MATERIAL = 1 << 16
};

struct ENgcRSAlphaCompareMode
{
    _GXCompare comp0;
    unsigned char ref0;
    _GXAlphaOp op;
    _GXCompare comp1;
    unsigned char ref1;
    unsigned char zCompBeforeTex;
};

struct ENgcRSBlendMode
{
    _GXBlendMode type;
    _GXBlendFactor src_factor;
    _GXBlendFactor dst_factor;
    _GXLogicOp op;
};

struct ENgcRSColorChannelState
{
    unsigned char enable;
    _GXColorSrc ambientSrc;
    _GXColorSrc materialSrc;
    unsigned int lightMask;
    _GXDiffuseFn diffuseFunc;
    _GXAttnFn attenuationFunc;
};

static const int E_NGCRS_NUM_COLOR_CHANNELS = 4;
static const int E_NGCRS_NUM_LIGHTS = 8;

struct ENgcRSLightingState
{
    _GXColor ambientColor;
    _GXColor materialColor;
    ENgcRSColorChannelState colorChannel[E_NGCRS_NUM_COLOR_CHANNELS];
    _GXLightObj lights[E_NGCRS_NUM_LIGHTS];
};

struct ENgcRSScissor
{
    unsigned int left;
    unsigned int top;
    unsigned int width;
    unsigned int height;
    bool operator!=(const ENgcRSScissor& o) const
    { return width != o.width || height != o.height || left != o.left || top != o.top; }
};

struct ENgcRSTevStage
{
    _GXTexCoordID orderCoord;
    _GXTexMapID orderMap;
    _GXChannelID orderColor;
    _GXTevColorArg colorA;
    _GXTevColorArg colorB;
    _GXTevColorArg colorC;
    _GXTevColorArg colorD;
    _GXTevOp colorOp;
    _GXTevBias colorBias;
    _GXTevScale colorScale;
    unsigned char colorClamp;
    _GXTevRegID colorOutReg;
    _GXTevAlphaArg alphaA;
    _GXTevAlphaArg alphaB;
    _GXTevAlphaArg alphaC;
    _GXTevAlphaArg alphaD;
    _GXTevOp alphaOp;
    _GXTevBias alphaBias;
    _GXTevScale alphaScale;
    unsigned char alphaClamp;
    _GXTevRegID alphaOutReg;
    _GXTevSwapSel rasSwapIndex;
    _GXTevSwapSel texSwapIndex;
};

static const int E_NGCRS_NUM_TEV_STAGES = 9;
static const int E_NGCRS_NUM_MODEL_MATRICES = 4;
static const int E_NGCRS_MAX_RENDER_PASSES = 2;
static const int E_NGCRS_NUM_TEXGENS = 6;
static const int E_NGCRS_STATE_STACK_SIZE = 9;
static const int E_NGCRS_VIEWPORT_STACK_SIZE = 5;

struct ENgcRSTevState
{
    unsigned char nStages;
    ENgcRSTevStage stage[E_NGCRS_NUM_TEV_STAGES];
};

struct ENgcRSViewport
{
    union
    {
        float vp[6];
        struct
        {
            float left;
            float top;
            float width;
            float height;
            float nearz;
            float farz;
        };
    };
};

struct ENgcRSZMode
{
    unsigned char compare_enable;
    _GXCompare func;
    unsigned char update_enable;
};

struct ENgcRenderStateStack
{
    ENgcRSZMode zMode;
    ENgcRSAlphaCompareMode alphaCompareMode;
    unsigned int geometryModes;
    unsigned int rasterModes;
};

struct ENgcRSViewportStack
{
    ENgcRSViewport viewport;
    ENgcRSScissor scissor;
};

struct GXTexCoordGen
{
    _GXTexCoordID dst;
    _GXTexGenType func;
    _GXTexGenSrc src;
    unsigned int mtx;
    unsigned char normalize;
    unsigned int postmtx;
    unsigned char sideProjection;
};

extern unsigned int ENgcRSTevFlagMap[GX_MAX_TEVSTAGE];
extern unsigned int ENgcRSLightFlagMap[E_NGCRS_NUM_COLOR_CHANNELS];

class ENgcRenderStateCache
{
private:
    friend class NGCRendererTevImpl;
    friend class ENgcRenderer;

public:
    void Invalidate() { modified = E_NGCRS_MODIFIED_ALL; }
    void SetTevOrder(_GXTevStageID stage, _GXTexCoordID coord, _GXTexMapID map, _GXChannelID color)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_TEV;
        tevModified |= ENgcRSTevFlagMap[stage];
        tevState.stage[stage].orderCoord = coord;
        tevState.stage[stage].orderMap = map;
        tevState.stage[stage].orderColor = color;
    }
    void SetTevColorIn(_GXTevStageID stage, _GXTevColorArg a, _GXTevColorArg b, _GXTevColorArg c, _GXTevColorArg d)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_TEV;
        tevModified |= ENgcRSTevFlagMap[stage];
        tevState.stage[stage].colorA = a;
        tevState.stage[stage].colorB = b;
        tevState.stage[stage].colorC = c;
        tevState.stage[stage].colorD = d;
    }
    void SetTevAlphaIn(_GXTevStageID stage, _GXTevAlphaArg a, _GXTevAlphaArg b, _GXTevAlphaArg c, _GXTevAlphaArg d)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_TEV;
        tevModified |= ENgcRSTevFlagMap[stage];
        tevState.stage[stage].alphaA = a;
        tevState.stage[stage].alphaB = b;
        tevState.stage[stage].alphaC = c;
        tevState.stage[stage].alphaD = d;
    }
    void SetTevColorOp(_GXTevStageID stage,
                       _GXTevOp op,
                       _GXTevBias bias,
                       _GXTevScale scale,
                       unsigned char clamp,
                       _GXTevRegID reg)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_TEV;
        tevModified |= ENgcRSTevFlagMap[stage];
        tevState.stage[stage].colorOp = op;
        tevState.stage[stage].colorBias = bias;
        tevState.stage[stage].colorScale = scale;
        tevState.stage[stage].colorClamp = clamp;
        tevState.stage[stage].colorOutReg = reg;
    }
    void SetTevAlphaOp(_GXTevStageID stage,
                       _GXTevOp op,
                       _GXTevBias bias,
                       _GXTevScale scale,
                       unsigned char clamp,
                       _GXTevRegID reg)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_TEV;
        tevModified |= ENgcRSTevFlagMap[stage];
        tevState.stage[stage].alphaOp = op;
        tevState.stage[stage].alphaBias = bias;
        tevState.stage[stage].alphaScale = scale;
        tevState.stage[stage].alphaClamp = clamp;
        tevState.stage[stage].alphaOutReg = reg;
    }
    void SetTevSwapMode(_GXTevStageID stage, _GXTevSwapSel ras, _GXTevSwapSel tex)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_TEV;
        tevModified |= E_NGCRS_TEVMODIFIED_SWAPMODE;
        tevState.stage[stage].rasSwapIndex = ras;
        tevState.stage[stage].texSwapIndex = tex;
    }
    void SetTevOutRegs(_GXTevStageID stage, _GXTevRegID colorReg, _GXTevRegID alphaReg)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_TEV;
        tevModified |= ENgcRSTevFlagMap[stage];
        tevState.stage[stage].colorOutReg = colorReg;
        tevState.stage[stage].alphaOutReg = alphaReg;
    }
    void SetBlendMode(_GXBlendMode type, _GXBlendFactor src, _GXBlendFactor dst, _GXLogicOp op)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_PIXELMODE;
        blendMode.type = type;
        blendMode.src_factor = src;
        blendMode.dst_factor = dst;
        blendMode.op = op;
    }
    unsigned int GetGeometryModes() const { return geometryModes; }
    void SetViewportAndScissor(const unsigned short& width, const unsigned short& height)
    {
        viewport.left = 0.0f;
        viewport.top = 0.0f;
        viewport.width = width;
        viewport.height = height;
        viewport.nearz = 0.0f;
        viewport.farz = 1.0f;
        scissor.left = 0;
        scissor.top = 0;
        scissor.width = width;
        scissor.height = height;
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_VIEWPORT | E_NGCRS_MODIFIED_SCISSOR;
    }
    void SetScissor(unsigned int left, unsigned int top, unsigned int width, unsigned int height)
    {
        scissor.left = left;
        scissor.top = top;
        scissor.width = width;
        scissor.height = height;
    }
    void SetZMode(unsigned char compareEnable, _GXCompare func, unsigned char updateEnable)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_PIXELMODE;
        zMode.compare_enable = compareEnable;
        zMode.func = func;
        zMode.update_enable = updateEnable;
    }
    void SetAlphaCompare(_GXCompare comp0, unsigned char ref0, _GXAlphaOp op, _GXCompare comp1, unsigned char ref1)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_PIXELMODE;
        alphaCompareMode.comp0 = comp0;
        alphaCompareMode.ref0 = ref0;
        alphaCompareMode.op = op;
        alphaCompareMode.comp1 = comp1;
        alphaCompareMode.ref1 = ref1;
    }
    void SetChanCtrl(_GXChannelID chan,
                     unsigned char enable,
                     _GXColorSrc ambSrc,
                     _GXColorSrc matSrc,
                     unsigned int lightMask,
                     _GXDiffuseFn diffFn,
                     _GXAttnFn attnFn)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_LIGHTING;
        lightModified |= ENgcRSLightFlagMap[chan];
        lightState.colorChannel[chan].enable = enable;
        lightState.colorChannel[chan].lightMask = lightMask;
        lightState.colorChannel[chan].ambientSrc = ambSrc;
        lightState.colorChannel[chan].materialSrc = matSrc;
        lightState.colorChannel[chan].attenuationFunc = attnFn;
        lightState.colorChannel[chan].diffuseFunc = diffFn;
    }
    void ClearGeometryMode(unsigned int mode) { geometryModes &= ~mode; }
    void SetTexCoordGen(_GXTexCoordID dst,
                        _GXTexGenType func,
                        _GXTexGenSrc src,
                        unsigned int mtx,
                        unsigned char normalize,
                        unsigned int postmtx)
    {
        texGen[dst].dst = dst;
        texGen[dst].func = func;
        texGen[dst].src = src;
        texGen[dst].mtx = mtx;
        texGen[dst].normalize = normalize;
        texGen[dst].postmtx = postmtx;
        texGen[dst].sideProjection = 0;
    }
    void SetTexCoordGenNoSide(_GXTexCoordID dst,
                              _GXTexGenType func,
                              _GXTexGenSrc src,
                              unsigned int mtx,
                              unsigned char normalize,
                              unsigned int postmtx)
    {
        texGen[dst].dst = dst;
        texGen[dst].func = func;
        texGen[dst].src = src;
        texGen[dst].mtx = mtx;
        texGen[dst].normalize = normalize;
        texGen[dst].postmtx = postmtx;
    }
    void SetVtxAttrType(_GXAttr attr, _GXAttrType type)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_VTXDESC;
        attrType[attr] = type;
    }
    void SetVtxAttrTypeNoFlag(_GXAttr attr, _GXAttrType type) { attrType[attr] = type; }
    void ClearVtxAttrTypes()
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_VTXDESC;
        attrType[GX_VA_PNMTXIDX] = GX_NONE;
        attrType[GX_VA_POS] = GX_NONE;
        attrType[GX_VA_NRM] = GX_NONE;
        attrType[GX_VA_CLR0] = GX_NONE;
        attrType[GX_VA_TEX0] = GX_NONE;
        attrType[GX_VA_TEX1] = GX_NONE;
        attrType[GX_VA_TEX2] = GX_NONE;
        attrType[GX_VA_TEX3] = GX_NONE;
        attrType[GX_VA_TEX4] = GX_NONE;
        attrType[GX_VA_TEX5] = GX_NONE;
    }
    void SetRasterModes(unsigned int modes)
    {
        rasterModes = modes;
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_PIXELMODE;
    }
    void SetZCompBeforeTex(unsigned char before)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_PIXELMODE;
        alphaCompareMode.zCompBeforeTex = before;
    }
    void SetAmbientColor(_GXColor color)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_LIGHTING;
        lightModified |= E_NGCRS_LIGHTMODIFIED_AMBIENT;
        lightState.ambientColor = color;
    }
    void SetMaterialColor(_GXColor color)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_LIGHTING;
        lightModified |= E_NGCRS_LIGHTMODIFIED_MATERIAL;
        lightState.materialColor = color;
    }
    void SetLight(int n, const _GXLightObj& light)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_LIGHTING;
        lightModified |= 1 << n;
        lightState.lights[n] = light;
    }
    void SetNumTevStages(unsigned char n)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_TEV;
        tevState.nStages = n;
    }
    void SetCurrentMtx(_GXPosNrmMtx mtx)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_TEXTUREMATRIX;
        currentMtx = mtx;
    }
    float GetViewportWidth() const { return viewport.width; }
    float GetViewportHeight() const { return viewport.height; }
    void SetProjection(ENgcRSProjectionType type, _GXPosNrmMtx mtx)
    {
        projType = type;
        currentMtx = mtx;
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_PROJECTION;
    }
    void RestoreProjection(ENgcRSProjectionType type, _GXPosNrmMtx mtx)
    {
        projType = type;
        currentMtx = mtx;
        modified |= E_NGCRS_MODIFIED_ANY;
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_PROJECTION;
    }
    void SetProjectionType(ENgcRSProjectionType type)
    {
        modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_PROJECTION;
        projType = type;
    }
    void InitMatrices();
    void InitToDefaults(unsigned short viWidth, unsigned short viHeight);
    void SaveState();
    void RestoreState();
    void SaveViewportState();
    void RestoreViewportState();
    void Reset(bool isWeighted);
    void Apply(bool isWeighted);

protected:
    _GXPosNrmMtx currentMtx;
    _GXPosNrmMtx _rsPrev_currentMtx;
    _GXAttrType attrType[GX_VA_MAX_ATTR];
    _GXAttrType _rsPrev_attrType[GX_VA_MAX_ATTR];
    ENgcRSTevState tevState;
    ENgcRSTevState _rsPrev_tevState;
    ENgcRSZMode zMode;
    ENgcRSZMode _rsPrev_zMode;
    ENgcRSAlphaCompareMode alphaCompareMode;
    ENgcRSAlphaCompareMode _rsPrev_alphaCompareMode;
    ENgcRSLightingState lightState;
    ENgcRSLightingState _rsPrev_lightState;
    int preReflectNumTevStages;
    int _rsPrev_preReflectNumTevStages;
    ENgcRSTevStage preReflectTevStage0;
    ENgcRSTevStage _rsPrev_preReflectTevStage0;
    ENgcRSBlendMode preReflectBlendMode;
    ENgcRSBlendMode _rsPrev_preReflectBlendMode;
    unsigned int preReflectRasterModes;
    unsigned int _rsPrev_preReflectRasterModes;
    int preReflectNumTexGens;
    int _rsPrev_preReflectNumTexGens;
    GXTexCoordGen preReflectTexGen0;
    GXTexCoordGen _rsPrev_preReflectTexGen0;
    unsigned char weighted;
    unsigned char _rsPrev_weighted;

public:
    unsigned int modified;
    unsigned int tevModified;
    unsigned int lightModified;
    ENgcRSBlendMode blendMode;
    ENgcRSBlendMode _rsPrev_blendMode;
    unsigned int geometryModes;
    unsigned int _rsPrev_geometryModes;
    unsigned int rasterModes;
    unsigned int _rsPrev_rasterModes;
    unsigned char texGens;
    unsigned char _rsPrev_texGens;
    GXTexCoordGen texGen[E_NGCRS_NUM_TEXGENS];
    GXTexCoordGen _rsPrev_texGen[E_NGCRS_NUM_TEXGENS];
    _GXCullMode cullMode;
    _GXCullMode _rsPrev_cullMode;
    float modelMatrix[E_NGCRS_NUM_MODEL_MATRICES][3][4];
    float viewMatrix[3][4];
    float modelViewMatrix[3][4];
    float textureMatrix[E_NGCRS_MAX_RENDER_PASSES][3][4];
    float _rsPrev_textureMatrix[E_NGCRS_MAX_RENDER_PASSES][3][4];
    float texturePtMatrix[E_NGCRS_MAX_RENDER_PASSES][3][4];
    float _rsPrev_texturePtMatrix[E_NGCRS_MAX_RENDER_PASSES][3][4];
    ENgcRSViewport viewport;
    ENgcRSViewport _rsPrev_viewport;
    ENgcRSScissor scissor;
    ENgcRSScissor _rsPrev_scissor;
    ENgcRSProjectionType projType;
    ENgcRSProjectionType _rsPrev_projType;

    static float rectOrthoMtx[4][4];
    static float screenOrthoMtx[4][4];
    static float projMtx[4][4];
    static ENgcRenderStateStack s_stateStack[E_NGCRS_STATE_STACK_SIZE];
    static ENgcRSViewportStack s_viewportStack[E_NGCRS_VIEWPORT_STACK_SIZE];
    static int s_stackPos;
    static int s_vpStackPos;
};

void SetOrthoProjectionMode(bool bWideScreen);
extern const _GXColor _gxBlack;

#endif
