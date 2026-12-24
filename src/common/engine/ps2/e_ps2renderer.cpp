#include "common/engine/ps2/e_ps2renderer.h"
#include "common/base/core/e_automutex.h"
#include "common/base/ps2/e_ps2interrupt.h"
#include "common/base/ps2/e_ps2sleep.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/core/e_scheduler.h"
#include "common/engine/ps2/e_ps2dl.h"
#include "common/engine/ps2/e_ps2engine.h"
#include "common/engine/ps2/e_ps2graphics.h"
#include "common/engine/ps2/e_ps2immediaterc.h"
#include "common/engine/ps2/e_ps2packet.h"
#include "common/engine/ps2/e_ps2texture.h"
#include "common/engine/ps2/e_ps2vu1.h"
#include <eekernel.h>
#include <eeregs.h>
#include <eestruct.h>
#include <libdma.h>
#include <libvifpk.h>

static const int kTextureBatchSize = 1456;
static const int kTextureRingAlignment = 128;
static const int kTextureTransferSize = 128;
static const int kTextureTransferEndSize = 48;
static const int kFrameBufferWidth = 640;
static const int kFrameBufferBlocks = 2560;
static const int kSubpixelBits = 4;
static const int kNumClearRegisters = 6;
static const int kMaxSwapsPending = 2;
static const int kVBlanksPerFrame = 2;
static const float kSuspendTimeout = 5.0f;

static const unsigned int kColorMask = 0x7fffffff;
static const unsigned int kDepthBaseMask = 0x1ff;
static const uint64_t kDepthWriteDisabled = SCE_GS_SET_ZBUF(0, 0, 1);
static const uint64_t kDepthTestAlways = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 1);

static EPs2Vu1Memory* const kVu1Memory = (EPs2Vu1Memory*)0x1100c000;

EPs2Renderer _ps2Renderer;
ERenderer* _pRend = NULL;
int _numVertices = 0;

const int EPs2Renderer::kMaxQueuedDisplayLists = 47;
const unsigned int EPs2Renderer::kTextureRingSize = 122880;

EPs2RendCommand* volatile EPs2Renderer::s_pRenderQueueHead = NULL;
EPs2RendCommand* volatile EPs2Renderer::s_pRenderQueueTail = NULL;
EPs2RendCommand* volatile EPs2Renderer::s_pTextureQueueHead = NULL;
EPs2RendCommand* volatile EPs2Renderer::s_pTextureQueueTail = NULL;
volatile bool EPs2Renderer::s_renderingActive = false;
volatile bool EPs2Renderer::s_textureLoadActive = false;
volatile bool EPs2Renderer::s_texturesWaitForRendering = false;
volatile bool EPs2Renderer::s_renderingWaitsForTextures = false;
volatile bool EPs2Renderer::s_suspended = false;
unsigned int EPs2Renderer::s_textureRingUsed = 0;
unsigned int EPs2Renderer::s_textureRingPeakUsed = 0;
unsigned int EPs2Renderer::s_textureRingAllocCount = 0;
unsigned char* EPs2Renderer::s_pTextureRing = NULL;
unsigned char* EPs2Renderer::s_pTextureRingWrite = NULL;
unsigned char* volatile EPs2Renderer::s_pTextureRingRead = NULL;
TGrowPool<EPs2RendCommand> EPs2Renderer::s_commandPool;

static u_long128 s_vifUnmaskPath3 = SCE_VIF1_SET_MSKPATH3(0);
static u_long128 s_vifMaskPath3 = SCE_VIF1_SET_MSKPATH3(kPath3Masked);

static inline void StartVif1Chain(const EPs2RendCommand* pCommand)
{
    *D_STAT = D_STAT_CIS1_M;
    *D1_QWC = 0;
    *D1_TADR = (unsigned int)pCommand->pData & kPhysicalAddressMask;

    unsigned int control = kStartVif1Chain;
    *D1_CHCR = control;
}

static inline void StartGifChain(const EPs2RendCommand* pCommand)
{
    *D_STAT = D_STAT_CIS2_M;
    *D2_QWC = 0;
    *D2_TADR = (unsigned int)pCommand->pData & kPhysicalAddressMask;

    unsigned int control = kStartGifChain;
    *D2_CHCR = control;
}

EPs2Renderer::EPs2Renderer() : m_vblankEvent(1)
{
    _pRend = this;
    m_movieMode = false;
    m_vblankHandlerId = 0;
    m_vif1HandlerId = 0;
    m_gifHandlerId = 0;
}

EPs2Renderer::~EPs2Renderer() { _pRend = NULL; }

void EPs2Renderer::Init()
{
    sceDmaReset(1);
    *D_CTRL = D_CTRL_DMAE_M | D_CTRL_RELE_M;

    m_frameBuffer = 0;
    m_swapsPending = 0;
    m_waitingForSwap = false;
    m_displayedFrameBuffer = 0;
    m_vblanksSinceSwap = 0;

    m_frame = 1;
    m_renderedFrame = 0;
    m_renderedTextureBatch = 0;
    m_loadedTextureBatch = 0;
    m_queuedTextureLoads = 0;
    m_completedTextureLoads = 0;

    m_useSecondBatchHalf = false;
    m_textureBatch = 1;
    m_textureBatchSize = kTextureBatchSize;
    m_textureBatchBlock = _ps2Gfx.m_textureBaseBlock;
    m_pTexturesToSend = NULL;
    m_numTexturesToSend = 0;

    m_numQueuedDisplayLists = 0;
    m_eventPending = false;
    m_pPendingEvent = NULL;

    InitVU1Memory();

    if (s_pTextureRing == NULL)
    {
        s_pTextureRing = (unsigned char*)((unsigned int)_ps2Engine.GetTextureRing() & ~kUncachedMask);
        SyncDCache(s_pTextureRing, s_pTextureRing + kTextureRingSize - 1);
        s_pTextureRingWrite = s_pTextureRing;
        s_pTextureRingRead = s_pTextureRing;
    }

    m_vblankHandlerId = AddIntcHandler2(INTC_VBLANK_S, VBlankHandler, 0, this);
    m_vif1HandlerId = AddDmacHandler2(DMAC_VIF1, Vif1Handler, 0, this);
    m_gifHandlerId = AddDmacHandler2(DMAC_GIF, GifHandler, 0, this);
    EnableHandlers();
}

void EPs2Renderer::InitVU1Memory()
{
    kVu1Memory->vertexTag[0] = SCE_GIF_SET_TAG(0, 1, 0, 0, SCE_GIF_PACKED, 3);
    kVu1Memory->vertexTag[1] = kVertexRegisters;
    kVu1Memory->registerTag[0] = SCE_GIF_SET_TAG(1, 0, 0, 0, SCE_GIF_PACKED, 1);
    kVu1Memory->registerTag[1] = SCE_GIF_PACKED_AD;

    kVu1Memory->unknown2 = EVec4(0.0f, 0.0f, 1.0f, 0.0f);
    kVu1Memory->maxPosition = EVec4(4095.9375f, 4095.9375f, 16777215.0f, 0.0f);
    kVu1Memory->maxColor = EVec4(255.0f, 255.0f, 255.0f, 127.0f);
    kVu1Memory->unknown5 = EVec4(127.0f, 127.0f, 127.0f, 127.0f);

    kVu1Memory->modelMatrices[0].Id();
    kVu1Memory->modelMatrices[1].Id();
    kVu1Memory->modelMatrices[2].Id();
    kVu1Memory->modelMatrices[3].Id();
    kVu1Memory->modelMatrices[4].Id();
    kVu1Memory->modelMatrices[5].Id();
    kVu1Memory->modelMatrices[6].Id();
    kVu1Memory->modelMatrices[7].Id();
    kVu1Memory->modelMatrices[8].Id();
    kVu1Memory->modelMatrices[9].Id();

    kVu1Memory->unknown46 = EVec4(127.0f, 127.0f, 127.0f, 127.0f);
    kVu1Memory->unknown47.Set(0.0f);
    kVu1Memory->unknown47[3][3] = 1.0f;
    kVu1Memory->unknown51.Set(0.0f);
    kVu1Memory->unknown55 = EVec4(127.0f, 127.0f, 127.0f, 127.0f);
    kVu1Memory->unknown56 = EVec4(127.0f, 127.0f, 127.0f, 127.0f);

    kVu1Memory->modes.geometryModes = 0;
    kVu1Memory->modes.rasterModes[0] = E_RASTER_GOURAUD;
    kVu1Memory->modes.rasterModes[1] = E_RASTER_GOURAUD | E_RASTER_CONTEXT2;
    kVu1Memory->modes.texCoordSources[0] = E_TCSRC_POSITION;
    kVu1Memory->modes.texCoordSources[1] = E_TCSRC_POSITION;
    kVu1Memory->modes.alpha = 1.0f;

    kVu1Memory->unknown59.Scale(1.0f / 127.0f);
    kVu1Memory->unknown63.Id();
    kVu1Memory->unknown67.Id();
    kVu1Memory->unknown72[3] = 613;
}

void EPs2Renderer::Shutdown()
{
    DisableHandlers();
    RemoveDmacHandler(DMAC_VIF1, m_vif1HandlerId);
    RemoveDmacHandler(DMAC_GIF, m_gifHandlerId);
    RemoveIntcHandler(INTC_VBLANK_S, m_vblankHandlerId);
    m_vif1HandlerId = 0;
    m_gifHandlerId = 0;
    m_vblankHandlerId = 0;
}

void EPs2Renderer::EnableHandlers()
{
    *VIF1_FIFO = s_vifUnmaskPath3;
    EnableDmac(DMAC_VIF1);
    EnableDmac(DMAC_GIF);
    EnableIntc(INTC_VBLANK_S);
}

void EPs2Renderer::DisableHandlers()
{
    DisableDmac(DMAC_VIF1);
    DisableDmac(DMAC_GIF);
    DisableIntc(INTC_VBLANK_S);
    *VIF1_FIFO = s_vifMaskPath3;
}

int EPs2Renderer::VBlankHandler(int cause, void* pArg, void* pAddress)
{
    ((EPs2Renderer*)pArg)->VBlank();
    ExitHandler();
    return 0;
}

int EPs2Renderer::Vif1Handler(int channel, void* pArg, void* pAddress)
{
    ((EPs2Renderer*)pArg)->RenderingComplete();
    ExitHandler();
    return 0;
}

int EPs2Renderer::GifHandler(int channel, void* pArg, void* pAddress)
{
    ((EPs2Renderer*)pArg)->TextureLoadsComplete();
    ExitHandler();
    return 0;
}

void EPs2Renderer::Clear(EPs2ImmediateRC* pRC,
                         const TRect<float>* pRect,
                         bool clearColor,
                         unsigned int color,
                         bool clearDepth,
                         float depth)
{
    if (!clearColor && !clearDepth)
    {
        return;
    }

    int left;
    int top;
    int right;
    int bottom;
    if (pRect)
    {
        left = (int)(pRect->left + 0.5f);
        top = (int)(pRect->top + 0.5f);
        right = (int)(pRect->right + 0.5f) + 1;
        bottom = (int)(pRect->bottom + 0.5f) + 1;
    }
    else
    {
        left = pRC->m_hardware.contexts[0].scissor.fields.left;
        top = pRC->m_hardware.contexts[0].scissor.fields.top;
        right = pRC->m_hardware.contexts[0].scissor.fields.right + 1;
        bottom = pRC->m_hardware.contexts[0].scissor.fields.bottom + 1;
    }

    left = (left << kSubpixelBits) + pRC->m_hardware.contexts[0].xyOffset.fields.x;
    right = (right << kSubpixelBits) + pRC->m_hardware.contexts[0].xyOffset.fields.x;
    top = (top << kSubpixelBits) + pRC->m_hardware.contexts[0].xyOffset.fields.y;
    bottom = (bottom << kSubpixelBits) + pRC->m_hardware.contexts[0].xyOffset.fields.y;

    if (depth <= 0.0f)
    {
        depth = 0.0f;
    }
    else if (depth >= 1.0f)
    {
        depth = 1.0f;
    }

    int z = (int)((1.0f - depth) * _ps2Gfx.GetNearZVal());

    int size = kNumClearRegisters * 2;
    pRC->ReservePacket((size >> 1) + 3);
    uint64_t* pRegister = pRC->BeginGsPacket(size);
    if (!pRegister)
    {
        return;
    }

    *pRegister++ = kDepthTestAlways;
    *pRegister++ = SCE_GS_TEST_1;

    uint64_t zBuf = pRC->m_hardware.contexts[0].zBuf.fields.buffer;
    if (!clearDepth || !(zBuf & kDepthBaseMask))
    {
        zBuf |= kDepthWriteDisabled;
    }

    *pRegister++ = zBuf;
    *pRegister++ = SCE_GS_ZBUF_1;
    *pRegister++ = SCE_GS_PRIM_SPRITE;
    *pRegister++ = SCE_GS_PRIM;
    *pRegister++ = color & kColorMask;
    *pRegister++ = SCE_GS_RGBAQ;
    *pRegister++ = SCE_GS_SET_XYZ(left, top, z);
    *pRegister++ = SCE_GS_XYZ3;
    *pRegister++ = SCE_GS_SET_XYZ(right, bottom, z);
    *pRegister++ = SCE_GS_XYZ2;

    pRC->RunMicroProgram(EPs2Vu1Programs::s_sendRegistersEntry >> kVu1InstructionShift);
}

void EPs2Renderer::ProcessRenderQueue(bool fromInterrupt)
{
    bool stop = true;
    do
    {
        EPs2RendCommand* pCommand = s_pRenderQueueHead;
        if (!pCommand)
        {
            break;
        }

        switch (pCommand->type)
        {
            case kCommandDisplayList:
                if (m_completedTextureLoads < pCommand->fence)
                {
                    s_renderingWaitsForTextures = true;
                }
                else
                {
                    s_renderingActive = true;
                    StartVif1Chain(pCommand);
                }

                stop = true;
                break;

            case kCommandSetupFrameBuffer:
                if (m_swapsPending >= kMaxSwapsPending)
                {
                    m_waitingForSwap = true;
                    stop = true;
                }
                else
                {
                    PopRenderCommand(pCommand);
                    stop = false;
                }
                break;

            case kCommandSwapBuffer:
                PopRenderCommand(pCommand);
                m_swapsPending++;
                stop = false;
                break;

            case kCommandCompletionEvent:
                if (fromInterrupt)
                {
                    pCommand->pEvent->InterruptSignal();
                    PopRenderCommand(pCommand);
                    stop = false;
                }
                else if (m_eventPending)
                {
                    stop = true;
                }
                else
                {
                    EEvent* pEvent = pCommand->pEvent;
                    m_eventPending = true;
                    m_pPendingEvent = pEvent;
                    PopRenderCommand(pCommand);
                    stop = false;
                }
                break;

            case kCommandEndFrame:
                m_renderedFrame = pCommand->fence;
                PopRenderCommand(pCommand);
                stop = false;
                break;

            case kCommandEndTextureBatch:
                m_renderedTextureBatch = pCommand->fence;
                if (s_texturesWaitForRendering)
                {
                    s_texturesWaitForRendering = false;
                    ProcessTextureQueue(fromInterrupt);
                }

                PopRenderCommand(pCommand);
                stop = false;
                break;
        }
    } while (!stop);
}

void EPs2Renderer::ProcessQueues(bool fromInterrupt)
{
    ProcessTextureQueue(fromInterrupt);
    ProcessRenderQueue(fromInterrupt);
}

void EPs2Renderer::ProcessTextureQueue(bool fromInterrupt)
{
    bool stop = true;
    do
    {
        EPs2RendCommand* pCommand = s_pTextureQueueHead;
        if (!pCommand)
        {
            break;
        }

        switch (pCommand->type)
        {
            case kCommandLoadTextures:
                s_textureLoadActive = true;
                stop = true;
                StartGifChain(pCommand);
                break;

            case kCommandEndTextureBatch:
                m_loadedTextureBatch = pCommand->fence;
                if (m_renderedTextureBatch < m_loadedTextureBatch - 1)
                {
                    s_texturesWaitForRendering = true;
                    stop = true;
                }
                else
                {
                    stop = false;
                    PopTextureCommand(pCommand);
                }
                break;
        }
    } while (!stop);
}

void EPs2Renderer::AddTextureCommand(EPs2RendCommand* pCommand)
{
    pCommand->pNext = NULL;
    if (s_pTextureQueueHead)
    {
        s_pTextureQueueTail->pNext = pCommand;
        s_pTextureQueueTail = pCommand;
    }
    else
    {
        s_pTextureQueueHead = pCommand;
        s_pTextureQueueTail = pCommand;
        ProcessTextureQueue(false);
    }
}

void EPs2Renderer::QueueDisplayList(void* pData, void* pRingEnd, int dataSize)
{
    DisableInterrupts();
    m_numQueuedDisplayLists++;
    EPs2RendCommand* pCommand = s_commandPool.Alloc();
    pCommand->type = kCommandDisplayList;
    pCommand->fence = m_queuedTextureLoads;
    pCommand->pData = pData;
    pCommand->dataSize = dataSize;
    pCommand->pRingEnd = pRingEnd;
    AddRenderCommand(pCommand);
    EnableInterrupts();
    SignalPendingEvent();
}

void EPs2Renderer::QueueTexture(EPs2Texture* pTexture)
{
    pTexture->m_textureBatch = m_textureBatch;
    pTexture->m_pNextToSend = m_pTexturesToSend;
    m_pTexturesToSend = pTexture;
    if (pTexture->m_pImageData)
    {
        m_numTexturesToSend++;
    }

    if (pTexture->m_hasPalette)
    {
        m_numTexturesToSend++;
    }

    SendTextures();
}

inline bool EPs2Renderer::IsTextureRingUsed(unsigned char* pStart, int size)
{
    unsigned char* pWrite = s_pTextureRingWrite;
    unsigned char* pRead = s_pTextureRingRead;
    if (pWrite == pRead)
    {
        return false;
    }

    if (pRead < pWrite)
    {
        return pStart < pWrite && pStart + size >= pRead;
    }
    return pStart < pWrite || pStart + size >= pRead;
}

void* EPs2Renderer::AllocTextureRing(int size)
{
    size = (size + kTextureRingAlignment - 1) & ~(kTextureRingAlignment - 1);
    s_textureRingAllocCount++;

    unsigned char* pStart = s_pTextureRingWrite;
    if (pStart + size >= s_pTextureRing + kTextureRingSize)
    {
        pStart = s_pTextureRing;
    }

    bool used = IsTextureRingUsed(pStart, size);
    while (used)
    {
        used = IsTextureRingUsed(pStart, size);
    }

    s_pTextureRingWrite = pStart + size;
    return pStart;
}

static inline uint64_t* AddTextureTransfer(uint64_t* p,
                                           const EPs2TextureTransfer& transfer,
                                           unsigned int block,
                                           const void* pData)
{
    *p++ = DmaCnt(6);
    *p++ = 0;
    *p++ = SCE_GIF_SET_TAG(4, 0, 0, 0, SCE_GIF_PACKED, 1);
    *p++ = SCE_GIF_PACKED_AD;
    *p++ = SCE_GS_SET_BITBLTBUF(0, 0, 0, block, transfer.bufferWidth, transfer.pixelFormat);
    *p++ = SCE_GS_BITBLTBUF;
    *p++ = 0;
    *p++ = SCE_GS_TRXPOS;
    *p++ = SCE_GS_SET_TRXREG(transfer.width, transfer.height);
    *p++ = SCE_GS_TRXREG;
    *p++ = 0;
    *p++ = SCE_GS_TRXDIR;
    *p++ = SCE_GIF_SET_TAG(transfer.numQuadwords, 1, 0, 0, SCE_GIF_IMAGE, 0);
    *p++ = 0;
    *p++ = DmaRef(pData, transfer.numQuadwords);
    *p++ = 0;
    return p;
}

void EPs2Renderer::SendTextures()
{
    m_queuedTextureLoads++;
    if (!m_pTexturesToSend)
    {
        return;
    }

    void* pPacket = AllocTextureRing(m_numTexturesToSend * kTextureTransferSize + kTextureTransferEndSize);
    uint64_t* p = (uint64_t*)((unsigned int)pPacket | kUncachedAccelerated);
    for (EPs2Texture* pTexture = m_pTexturesToSend; pTexture; pTexture = pTexture->m_pNextToSend)
    {
        if (pTexture->m_hasPalette)
        {
            p = AddTextureTransfer(p, pTexture->m_paletteTransfer, pTexture->m_paletteBlock,
                                   pTexture->m_pPaletteTransferData);
        }

        if (pTexture->m_pImageData)
        {
            p = AddTextureTransfer(p, pTexture->m_imageTransfer, pTexture->m_imageBlock, pTexture->m_pImageData);
        }
    }

    m_pTexturesToSend = NULL;
    m_numTexturesToSend = 0;

    *p++ = DmaEnd(2);
    *p++ = 0;
    *p++ = SCE_GIF_SET_TAG(1, 1, 0, 0, SCE_GIF_PACKED, 1);
    *p++ = SCE_GIF_PACKED_AD;
    *p++ = 0;
    *p++ = SCE_GS_TEXFLUSH;

    DisableInterrupts();
    EPs2RendCommand* pCommand = s_commandPool.Alloc();
    pCommand->type = kCommandLoadTextures;
    pCommand->pData = pPacket;
    pCommand->fence = m_queuedTextureLoads;
    pCommand->pRingEnd = s_pTextureRingWrite;
    AddTextureCommand(pCommand);
    EnableInterrupts();
    SignalPendingEvent();
}

void EPs2Renderer::NextTextureBatch()
{
    if (m_useSecondBatchHalf)
    {
        m_useSecondBatchHalf = false;
        m_textureBatchBlock = _ps2Gfx.m_textureBaseBlock;
    }
    else
    {
        m_useSecondBatchHalf = true;
        m_textureBatchBlock = _ps2Gfx.m_textureBaseBlock + kTextureBatchSize;
    }

    m_textureBatchSize = kTextureBatchSize;

    DisableInterrupts();
    EPs2RendCommand* pCommand = s_commandPool.Alloc();
    pCommand->type = kCommandEndTextureBatch;
    pCommand->fence = m_textureBatch;
    AddTextureCommand(pCommand);

    pCommand = s_commandPool.Alloc();
    pCommand->type = kCommandEndTextureBatch;
    pCommand->fence = m_textureBatch;
    AddRenderCommand(pCommand);

    m_textureBatch++;
    EnableInterrupts();
    SignalPendingEvent();
}

void EPs2Renderer::QueueSetupFrameBuffer()
{
    DisableInterrupts();
    EPs2RendCommand* pCommand = s_commandPool.Alloc();
    pCommand->type = kCommandSetupFrameBuffer;
    AddRenderCommand(pCommand);
    EnableInterrupts();
    SignalPendingEvent();
}

void EPs2Renderer::QueueSwapBuffer()
{
    DisableInterrupts();
    EPs2RendCommand* pCommand = s_commandPool.Alloc();
    pCommand->type = kCommandSwapBuffer;
    AddRenderCommand(pCommand);
    EnableInterrupts();
    SignalPendingEvent();
}

void EPs2Renderer::QueueCompletionEvent(EEvent& event)
{
    DisableInterrupts();
    EPs2RendCommand* pCommand = s_commandPool.Alloc();
    pCommand->type = kCommandCompletionEvent;
    pCommand->pEvent = &event;
    AddRenderCommand(pCommand);
    EnableInterrupts();
    SignalPendingEvent();
}

void EPs2Renderer::QueueEndFrame(uint64_t frame)
{
    DisableInterrupts();
    EPs2RendCommand* pCommand = s_commandPool.Alloc();
    pCommand->type = kCommandEndFrame;
    pCommand->fence = frame;
    AddRenderCommand(pCommand);
    EnableInterrupts();
    SignalPendingEvent();
}

void EPs2Renderer::Suspend()
{
    _ps2ImmediateRC.Flush();

    float startTime = _sysclock.GetSec();
    ESleep sleep;
    while (s_pRenderQueueHead || s_pTextureQueueHead)
    {
        if (_sysclock.GetSec() > startTime + kSuspendTimeout)
        {
            return;
        }

        sleep.Sleep(1);
    }

    s_suspended = true;
    while (s_pRenderQueueHead || s_pTextureQueueHead) {}
}

void EPs2Renderer::Resume() { s_suspended = false; }

int EPs2Renderer::SetupFrameBuffer()
{
    unsigned int block = _ps2Gfx.m_pDisplayBlock->address / EPs2VramManager::kBlockSize;
    block += m_frameBuffer * kFrameBufferBlocks;
    _ps2Gfx.m_pDisplayTexture->SetFrameBufferAddress(block, kFrameBufferWidth, _ps2Gfx.m_displayHeight);
    return m_frameBuffer;
}

void EPs2Renderer::TextureLoadsComplete()
{
    if (!s_textureLoadActive)
    {
        return;
    }

    s_textureLoadActive = false;
    if (s_suspended)
    {
        return;
    }

    EPs2RendCommand* pCommand = s_pTextureQueueHead;
    if (pCommand->pRingEnd)
    {
        s_pTextureRingRead = (unsigned char*)pCommand->pRingEnd;
    }

    m_completedTextureLoads = pCommand->fence;
    PopTextureCommand(pCommand);
    ProcessTextureQueue(true);

    if (s_renderingWaitsForTextures)
    {
        s_renderingWaitsForTextures = false;
        ProcessRenderQueue(true);
    }
}

void EPs2Renderer::RenderingComplete()
{
    if (!s_renderingActive)
    {
        return;
    }

    s_renderingActive = false;
    if (s_suspended)
    {
        return;
    }

    EPs2RendCommand* pCommand = s_pRenderQueueHead;
    if (pCommand->pRingEnd)
    {
        _ps2ImmediateRC.m_pRingRead = pCommand->pRingEnd;
    }

    PopRenderCommand(pCommand);
    m_numQueuedDisplayLists--;
    ProcessRenderQueue(true);
}

void EPs2Renderer::VBlank()
{
    m_vblankEvent.InterruptSignal();
    _pSched->m_vblankCount++;
    m_vblanksSinceSwap++;
    if (m_swapsPending < kMaxSwapsPending)
    {
        return;
    }

    if (_ps2Renderer.m_movieMode ? (int)((*GS_CSR >> GS_CSR_FIELD_O) & 1) : m_vblanksSinceSwap < kVBlanksPerFrame)
    {
        return;
    }

    _ps2Gfx.DoSwapBuffer(m_displayedFrameBuffer);
    m_swapsPending--;
    m_vblanksSinceSwap = 0;
    if (m_waitingForSwap)
    {
        m_waitingForSwap = false;
        EPs2RendCommand* pCommand = s_pRenderQueueHead;
        PopRenderCommand(pCommand);
        ProcessRenderQueue(true);
    }
}

void EPs2Renderer::EndFrame()
{
    QueueEndFrame(m_frame);
    m_frame++;

    EPs2Graphics::DeletePendingObjects();
}

void EPs2Renderer::EndFrameAndWait()
{
    EndFrame();
    WaitForCompletion(m_textureBatch - 1, m_frame - 1);
}

void EPs2Renderer::SendMovieFrame(void* pData)
{
    Suspend();
    s_textureLoadActive = true;
    *D_STAT = D_STAT_CIS2_M;
    *D2_QWC = 0;
    *D2_TADR = (unsigned int)pData & kPhysicalAddressMask;
    *D2_CHCR = kStartGifChain;
    while (s_textureLoadActive) {}
    Resume();
}
