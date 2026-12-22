#include "common/engine/resource/e_rcharacter.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_typeinfo.h"
#include "common/base/core/e_dataheader.h"
#include "common/base/core/e_file.h"
#include "common/base/core/e_filecommonoperextract.h"

E_IMPLEMENT_TYPE(ERCharacter, 0);

ERCharacter::ERCharacter() {}

ERCharacter::~ERCharacter() {}

inline EFile& operator>>(EFile& s, ECharacterNode& node)
{
    s >> node.nParentIndex;
    s >> node.childIndices;
    s.Read(&node.vPivot, sizeof(node.vPivot));
    s.Read(&node.qLocal, sizeof(node.qLocal));
    unsigned char b;
    s.Read(&b, 1);
    node.localRotIsIdentity = b != 0;
    s.Read(&node.mLocalRot, sizeof(node.mLocalRot));
    s.Read(&node.mInvLocalRot, sizeof(node.mInvLocalRot));
    s >> node.name;
    return s;
}

inline EFile& operator>>(EFile& s, TArray<ECharacterNode, TArrayERCharacterAllocator>& a)
{
    int n;
    s >> n;
    a.SetSize(n, 0);
    int i = 0;
    if (n > 0)
    {
        for (; i < n; i++)
        {
            s >> a[i];
        }
    }
    return s;
}

static const int kCharacterVersion = 9;

void ERCharacter::Load(EFile& s)
{
    EDataHeader resourceHeader;
    if (resourceHeader.Read(s, 'CHRC', kCharacterVersion, kCharacterVersion))
    {
        E_ASSERT(resourceHeader.GetName());
    }
    else
    {
        EString name;
        s >> name;
    }

    s >> m_nodes >> m_boundSphere >> m_radius;
}

void ERCharacter::Refresh(EFile* pFile)
{
    if (pFile)
    {
        Load(*pFile);
    }
}
