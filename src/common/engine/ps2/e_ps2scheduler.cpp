#include "common/engine/ps2/e_ps2scheduler.h"

EPs2Scheduler _ps2Scheduler;
EScheduler* _pSched = NULL;

bool EPs2Scheduler::Init() { return true; }

void EPs2Scheduler::QueueSetupFrameBuffer(int) {}

void EPs2Scheduler::QueueDisplayList(EDL*, bool) {}

void EPs2Scheduler::QueueSwapBuffer(int, int) {}

void EPs2Scheduler::QueueCompletionEvent(EEvent&) {}

void EPs2Scheduler::Flush() {}

void EPs2Scheduler::TextureLoadsComplete(ESchedCommand*) {}

void EPs2Scheduler::RenderingComplete(ESchedCommand*) {}

void EPs2Scheduler::RendFrameComplete(ESchedCommand*) {}

int EPs2Scheduler::GetLastRetraceCount() { return 0; }

int EPs2Scheduler::GetVBlankCount() { return m_vblankCount; }

void EPs2Scheduler::ResetVBlankCount() { m_vblankCount = 0; }

int EPs2Scheduler::GetFrameCount() { return m_frameCount; }

void EPs2Scheduler::ResetFrameCount() { m_frameCount = 0; }

EPs2Scheduler::EPs2Scheduler() { _pSched = this; }

EPs2Scheduler::~EPs2Scheduler() {}
