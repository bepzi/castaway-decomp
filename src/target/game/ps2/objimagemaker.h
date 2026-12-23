#ifndef TARGET_GAME_PS2_OBJIMAGEMAKER_H
#define TARGET_GAME_PS2_OBJIMAGEMAKER_H

#include <EASTL/vector.h>

class CUnlockDisplay;
class EMat4;

class ObjImageMaker
{
public:
    virtual ~ObjImageMaker();

private:
    struct UnknownEntry
    {
        int m_unknown0[4];
        char* m_unknown16;
        char* m_unknown20;
        int m_unknown24;
    };

    int m_unknown0[42];
    CUnlockDisplay* m_pDisplay;
    EMat4* m_pUnknown172;
    int m_unknown176[5];
    eastl::vector<int> m_unknown196;
    eastl::vector<int> m_unknown212;
    char* m_unknown228;
    char* m_unknown232;
    int m_unknown236;
    char* m_unknown240;
    int m_unknown244[2];
    eastl::vector<UnknownEntry> m_unknownEntries;
    eastl::vector<float> m_unknown268;
};

#endif
