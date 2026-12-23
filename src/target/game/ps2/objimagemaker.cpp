#include "target/game/ps2/objimagemaker.h"
#include "common/base/core/e_mat4.h"
#include "target/game/unlockdisplay.h"

ObjImageMaker::~ObjImageMaker()
{
    for (int i = 0; i < (int)m_unknownEntries.size(); i++)
    {
        delete[] m_unknownEntries[i].m_unknown16;
        delete[] m_unknownEntries[i].m_unknown20;
    }

    delete m_pUnknown172;
    delete m_pDisplay;
    delete[] m_unknown240;
    delete[] m_unknown232;
    delete[] m_unknown228;
}
