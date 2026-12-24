#ifndef COMMON_ENGINE_PS2_E_PS2RENDERER_H
#define COMMON_ENGINE_PS2_E_PS2RENDERER_H

#include <EABase/eabase.h>
#include "common/base/core/e_event.h"
#include "common/base/core/e_growpool.h"
#include "common/base/core/e_rect.h"
#include "common/engine/graphics/e_renderer.h"

class EPs2ImmediateRC;
class EPs2Texture;

struct EPs2RendCommand
{
    EPs2RendCommand* pNext;
    int type;
    void* pData;
    EEvent* pEvent;
    void* pRingEnd;
    int dataSize;
    uint64_t fence;
};

class EPs2Renderer : public ERenderer
{
public:
    enum CommandType
    {
        kCommandDisplayList = 2,
        kCommandLoadTextures = 3,
        kCommandSetupFrameBuffer = 4,
        kCommandSwapBuffer = 5,
        kCommandCompletionEvent = 6,
        kCommandEndFrame = 7,
        kCommandEndTextureBatch = 9
    };

    static const int kMaxQueuedDisplayLists;
    static const unsigned int kTextureRingSize;

    EPs2Renderer();
    virtual ~EPs2Renderer();
    void Init();
    void Shutdown();
    void Clear(EPs2ImmediateRC* pRC,
               const TRect<float>* pRect,
               bool clearColor,
               unsigned int color,
               bool clearDepth,
               float depth);
    void QueueDisplayList(void* pData, void* pRingEnd, int dataSize);
    void QueueTexture(EPs2Texture* pTexture);
    void QueueSetupFrameBuffer();
    void QueueSwapBuffer();
    void QueueCompletionEvent(EEvent& event);
    void QueueEndFrame(uint64_t frame);
    void NextTextureBatch();
    void EndFrame();
    void EndFrameAndWait();
    void Suspend();
    void Resume();
    int SetupFrameBuffer();
    void SendMovieFrame(void* pData);
    uint64_t GetFrame() const { return m_frame; }
    uint64_t GetRenderedFrame() { return m_renderedFrame; }
    uint64_t GetRenderedTextureBatch() { return m_renderedTextureBatch; }
    uint64_t GetLoadedTextureBatch() { return m_loadedTextureBatch; }
    void WaitForVBlank() { m_vblankEvent.Wait(); }
    void WaitForCompletion(uint64_t textureBatch, uint64_t frame)
    {
        uint64_t lastFrame = GetFrame() - 1;
        while (GetRenderedFrame() < lastFrame || GetLoadedTextureBatch() < textureBatch || GetRenderedFrame() < frame)
        {
        }
    }
    uint64_t GetCompletedTextureLoads() { return m_completedTextureLoads; }
    int GetNumQueuedDisplayLists() { return m_numQueuedDisplayLists; }

    static unsigned int GetTextureRingSizeKB() { return kTextureRingSize >> 10; }
    static unsigned int GetTextureRingUsed() { return s_textureRingUsed; }
    static unsigned int GetTextureRingPeakUsed() { return s_textureRingPeakUsed; }
    static unsigned int GetTextureRingAllocCount() { return s_textureRingAllocCount; }
    static void ResetTextureRingUsed() { s_textureRingUsed = 0; }
    static void ResetTextureRingPeakUsed() { s_textureRingPeakUsed = 0; }

    bool HasMoreDisplayListsQueued(int count) const { return m_numQueuedDisplayLists > count; }

    unsigned int m_textureBatchBlock;
    unsigned int m_textureBatchSize;
    bool m_movieMode;

protected:
    friend class EPs2Vu1Programs;

    static int VBlankHandler(int cause, void* pArg, void* pAddress);
    static int Vif1Handler(int channel, void* pArg, void* pAddress);
    static int GifHandler(int channel, void* pArg, void* pAddress);
    void EnableHandlers();
    void DisableHandlers();
    void InitVU1Memory();
    void AddRenderCommand(EPs2RendCommand* pCommand)
    {
        pCommand->pNext = NULL;
        if (s_pRenderQueueHead)
        {
            s_pRenderQueueTail->pNext = pCommand;
            s_pRenderQueueTail = pCommand;
        }
        else
        {
            s_pRenderQueueHead = pCommand;
            s_pRenderQueueTail = pCommand;
            ProcessRenderQueue(false);
        }
    }
    static void PopRenderCommand(EPs2RendCommand* pCommand)
    {
        s_pRenderQueueHead = pCommand->pNext;
        s_commandPool.Free(pCommand);
    }
    static void PopTextureCommand(EPs2RendCommand* pCommand)
    {
        s_pTextureQueueHead = pCommand->pNext;
        s_commandPool.Free(pCommand);
    }
    void AddTextureCommand(EPs2RendCommand* pCommand);
    void ProcessRenderQueue(bool fromInterrupt);
    void ProcessTextureQueue(bool fromInterrupt);
    void ProcessQueues(bool fromInterrupt);
    void* AllocTextureRing(int size);
    bool IsTextureRingUsed(unsigned char* pStart, int size);
    void SendTextures();
    void SignalPendingEvent()
    {
        if (m_eventPending)
        {
            EEvent* pEvent = m_pPendingEvent;
            m_eventPending = false;
            pEvent->Signal();
        }
    }
    void VBlank();
    void RenderingComplete();
    void TextureLoadsComplete();

    int m_vblankHandlerId;
    int m_vif1HandlerId;
    int m_gifHandlerId;

public:
    EEvent m_vblankEvent;

protected:
    bool m_eventPending;
    EEvent* m_pPendingEvent;

public:
    volatile int m_numQueuedDisplayLists;
    volatile uint64_t m_renderedFrame;
    uint64_t m_frame;
    uint64_t m_textureBatch;
    volatile uint64_t m_renderedTextureBatch;
    volatile uint64_t m_loadedTextureBatch;

protected:
    uint64_t m_queuedTextureLoads;
    volatile uint64_t m_completedTextureLoads;
    bool m_useSecondBatchHalf;
    EPs2Texture* m_pTexturesToSend;
    int m_numTexturesToSend;

public:
    int m_frameBuffer;
    int m_displayedFrameBuffer;

protected:
    int m_swapsPending;
    bool m_waitingForSwap;
    int m_vblanksSinceSwap;

    static EPs2RendCommand* volatile s_pRenderQueueHead;
    static EPs2RendCommand* volatile s_pRenderQueueTail;
    static EPs2RendCommand* volatile s_pTextureQueueHead;
    static EPs2RendCommand* volatile s_pTextureQueueTail;
    static volatile bool s_renderingActive;
    static volatile bool s_textureLoadActive;
    static volatile bool s_texturesWaitForRendering;
    static volatile bool s_renderingWaitsForTextures;
    static volatile bool s_suspended;
    static unsigned int s_textureRingUsed;
    static unsigned int s_textureRingPeakUsed;
    static unsigned int s_textureRingAllocCount;
    static unsigned char* s_pTextureRing;
    static unsigned char* s_pTextureRingWrite;
    static unsigned char* volatile s_pTextureRingRead;
    static TGrowPool<EPs2RendCommand> s_commandPool;
};

extern EPs2Renderer _ps2Renderer;

#endif
