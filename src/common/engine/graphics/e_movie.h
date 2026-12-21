#ifndef COMMON_ENGINE_GRAPHICS_E_MOVIE_H
#define COMMON_ENGINE_GRAPHICS_E_MOVIE_H

class EFile;

class EMovie
{
public:
    virtual bool Load(EFile*, unsigned int, unsigned int, unsigned int) = 0;
    virtual void Start(int, int) = 0;
    virtual void Stop() = 0;
    virtual void Reset() = 0;
    virtual bool IsFinished() = 0;
    virtual void Update();
    virtual ~EMovie() {}

protected:
    int m_MovieX;
    int m_MovieY;
};

#endif
