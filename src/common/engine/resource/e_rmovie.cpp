#include "common/engine/resource/e_rmovie.h"
#include "common/engine/graphics/e_graphics.h"

ERMovie::ERMovie(EFile* pFile, unsigned int start, unsigned int length, unsigned int id)
{
    m_pFile = pFile;
    m_Start = start;
    m_Length = length;
    m_movieId = id;
    m_pMovie = NULL;

    m_pMovie = _pGfx->CreateMovie();
    if (!m_pMovie->Load(pFile, start, length, id))
    {
        _pGfx->Destroy(m_pMovie);
        m_pMovie = NULL;
    }
}

ERMovie::~ERMovie()
{
    if (m_pMovie)
    {
        _pGfx->Destroy(m_pMovie);
        m_pMovie = NULL;
    }
}

void ERMovie::Start(int x, int y)
{
    if (m_pMovie)
    {
        m_pMovie->Start(x, y);
    }
}

void ERMovie::Stop()
{
    if (m_pMovie)
    {
        m_pMovie->Stop();
    }
}

void ERMovie::Update()
{
    if (m_pMovie)
    {
        m_pMovie->Update();
    }
}

bool ERMovie::IsFinished()
{
    bool finished = true;
    if (m_pMovie && !m_pMovie->IsFinished())
    {
        finished = false;
    }
    return finished;
}
