#ifndef COMMON_ENGINE_GRAPHICS_E_MOVIE_H
#define COMMON_ENGINE_GRAPHICS_E_MOVIE_H

class EFile;

class EMovie
{
public:
    virtual bool Load(EFile*, unsigned int, unsigned int, unsigned int) { return false; }
    virtual void Start(int x, int y)
    {
        m_MovieX = x;
        m_MovieY = y;
    }
    virtual void Stop() {}
    virtual void Reset() {}
    virtual bool IsFinished() { return true; }
    virtual void Update();
    virtual ~EMovie() {}
    EMovie() {}

protected:
    int m_MovieX;
    int m_MovieY;
};

#endif
