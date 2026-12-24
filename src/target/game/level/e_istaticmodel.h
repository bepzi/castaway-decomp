#ifndef TARGET_GAME_LEVEL_E_ISTATICMODEL_H
#define TARGET_GAME_LEVEL_E_ISTATICMODEL_H

#include <stddef.h>
#include "target/game/level/e_igameinstance.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class E3DWindow;
class EAnimController;
class EBoundSphere;
class EInstance;
struct ELevelDrawData;
class EMat4;
class EOrderTableData;
class ERC;
class ERModel;
class ERTexture;
class EFile;
class EStream;
class ETypeInfo;
class EVec3;
class InstanceData;

class EIStaticModel : public EIGameInstance
{
public:
    enum ERenderPassReplaceTexture
    {
        kReplaceFirstPassTexture = 0,
        kReplaceSecondPassTexture = 1,
        kBothPassesTexture = 2
    };

public:
    E_DECLARE_ALIGNED_TYPE(EIStaticModel, EIGameInstance);
    virtual ~EIStaticModel();
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual unsigned int VisibilityTest(E3DWindow& win);
    virtual void Draw(ELevelDrawData& renderParam);
    virtual void DrawShadow(ELevelDrawData& renderParam);
    virtual void SetOrient(const EMat4& mOrient);
    virtual void RebuildShaders();
    virtual const char* GetInstName(EInstance::InstType& type);
    virtual void RegisterFloor();
    virtual void GetBoundSphere(EBoundSphere& bs);
    virtual void GetPos(EVec3& vPos) { vPos = m_mNonScaledOrient[3]; }
    virtual bool HasModifiableColor();
    virtual void ModifyColor(unsigned int materialColorOverride);
    virtual void RealizeShaderTuning();
    virtual void DrawAsShadow(ELevelDrawData& renderParam);
    virtual unsigned int GetModifiableColor();
    virtual InstanceData* GetInstanceData() { return &m_instanceData; }
    virtual void GetAnchorPos(EMat4& m, int) { m = m_mOrient; }
    bool IsSkydome() const
    { return m_instanceData.m_pDigest && (m_instanceData.m_pDigest->m_nShaderFlags & E_SHADER_SORT_SKYDOME); }
    void GetOrient(EMat4& m) const { m = m_mNonScaledOrient; }
    const EMat4& GetOrient() const { return m_mNonScaledOrient; }
    const EMat4& GetAdjDrawMatrix() const { return m_mAdjOrient; }
    EIStaticModel();
    void Setup(EInstance* shadowOwner, EAnimController* pAC);
    void DeallocateModel();
    void SetModel(unsigned int modelId, bool fadeAsWall, EInstance* shadowOwner, EAnimController* pAC);
    void SlamOrient(const EMat4& mOrient, const EMat4& mOrient2);
    void SetupModel(EInstance* shadowOwner, EAnimController* pAC);
    void BuildDigests();
    void SetupBounds();
    static void AnimOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd);
    void ChangeShader(unsigned int oldId, unsigned int newId);
    void ChangeShader(ERShader* pOldShader, unsigned int newId);
    void ChangeShader(ERShader* pOldShader, ERShader* pNewShader);
    bool HasMultiShader();
    void ReplaceTexture(ERTexture* pOldTexture, ERTexture* pNewTexture);
    void ReplaceBaseTexture(ERTexture* pTexture,
                            unsigned int altShaderID,
                            ERTexture* pAltTexture,
                            EIStaticModel::ERenderPassReplaceTexture eReplaceRenderPassTexture);
    void DrawImmediate(ERC* prc, EAnimController* pAC);
    void DrawImmediateNoShader(ERC* prc, EAnimController* pAC);
    void DrawImmediate(ERC* prc, EAnimController* pAC, unsigned int shaderId);
    EMat4* GetDrawMatrix() { return &m_mOrient; }
    unsigned int GetModelId() const { return m_instanceData.m_modelId; }
    ERModel* GetModel() const { return m_instanceData.m_pModel; }

protected:
    EAnimController* m_AC;
    EMat4 m_mOrient;
    EMat4 m_mAdjOrient;
    EMat4 m_mNonScaledOrient;
    InstanceData m_instanceData;
    int m_bMatsInDL;

    static float s_ghostAlphaFixed;
};

EStream& operator<<(EStream& s, EIStaticModel* pD);
EStream& operator>>(EStream& s, EIStaticModel*& pD);
EFile& operator>>(EFile& s, EIStaticModel*& pD);

#endif
