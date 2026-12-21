#ifndef TARGET_GAME_CAS_SIMTEXTUREPART_H
#define TARGET_GAME_CAS_SIMTEXTUREPART_H

#include "target/game/cas/simbodypart_enums.h"
#include "common/base/core/e_string.h"

class ERTexture;
struct ETextureDef;
class SimModelTSC6;

class SimTexturePart
{
public:
    virtual ~SimTexturePart();
    virtual void Init(SimModelTSC6* pSimModel, Sim::eSimPartsMapLocation nQuadrantNumber, const char* szName);
    ERTexture* GetTexture() const { return m_pTexture; }
    char* GetBaseName() const { return m_strBaseName.c_str(); }
    bool IsHighRes() const { return m_bHighRes; }
    SimTexturePart();
    static void GetSkinTextureDef(ETextureDef& td, bool bHighRes);
    void Create(const char* szBaseName, bool bHighRes);
    void Composite();
    void Deallocate();
    ERTexture* SwapChangingData(ERTexture* pNew);

protected:
    SimModelTSC6* m_pSimModel;
    ERTexture* m_pTexture;
    EString m_strQuadrantName;
    EString m_strBaseName;
    EString m_strCompositeTextureName;
    unsigned char m_nQuadrantNumber;
    bool m_bHighRes;
};

#endif
