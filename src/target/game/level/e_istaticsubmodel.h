#ifndef TARGET_GAME_LEVEL_E_ISTATICSUBMODEL_H
#define TARGET_GAME_LEVEL_E_ISTATICSUBMODEL_H

#include <stddef.h>
#include "common/base/core/e_array.h"
#include "target/game/level/e_instance.h"
#include "target/game/level/e_igameinstance.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class DigestGeomShaderPtr;
class E3DWindow;
class EBoundSphere;
class EFile;
class EIStaticSubModel;
struct ELevelDrawData;
class ELevelManager;
class EMat4;
class EOrderTableData;
class ERC;
class EStream;
class ETypeInfo;
class EVec3;
class InstanceData;
class TArrayDefaultAllocator;

class EIStaticSubModel : public EInstance
{
public:
    E_DECLARE_ALIGNED_TYPE(EIStaticSubModel, EInstance);
    virtual ~EIStaticSubModel();
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual void Load(EFile& s);
    virtual unsigned int VisibilityTest(E3DWindow& win);
    virtual void Draw(ELevelDrawData& renderParam);
    virtual void DrawWireFrame(ERC* prc);
    virtual void RebuildShaders();
    virtual const char* GetInstName(EInstance::InstType& type);
    virtual void GetBoundSphere(EBoundSphere& b);
    virtual bool HasModifiableColor();
    virtual void ModifyColor(unsigned int materialColorOverride);
    virtual void RealizeShaderTuning();
    virtual unsigned int GetModifiableColor();
    virtual InstanceData* GetInstanceData() { return &m_instanceData; }
    virtual unsigned int GetSubModelId() { return m_subModelId; }
    virtual EIStaticSubModel* GetStaticSubModel() { return this; }
    EIStaticSubModel();
    void Deallocate();
    void DeallocateModel();
    void SetupModel();
    void BuildDigests();
    void DrawImmediate(ERC* prc);
    void DrawWithShadow(ELevelDrawData& renderParam, EMat4& shadowMatrix, E3DWindow* pShadowWin, float shadowAlpha);
    static void SkyOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd);
    static void FaceOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd);
    static void OrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd);
    bool IsLevel();
    void GetSubModelShaderIndexList(TArray<unsigned int, TArrayDefaultAllocator>& smsIdArr, E3DWindow* pWin);
    void GetSubModelShaderIndexList(TArray<unsigned int, TArrayDefaultAllocator>& smsIdArr,
                                    TArray<unsigned int, TArrayDefaultAllocator>& smsCheckArr,
                                    E3DWindow* pWin,
                                    TArray<EVec3, TArrayDefaultAllocator>& smsCenters);
    void DrawBeforeLevel(ELevelDrawData& renderParam,
                         EOrderTableData& otd,
                         const DigestGeomShaderPtr* pDigest,
                         bool isAlphaFadeOn);
    void DrawNormal(ELevelDrawData& renderParam,
                    EOrderTableData& otd,
                    const DigestGeomShaderPtr* pDigest,
                    bool isAlphaFadeOn);
    EBoundSphere& GetBoundSphere() { return m_instanceData.m_boundSphere; }

protected:
    unsigned int m_subModelId;
    InstanceData m_instanceData;
    TArray<unsigned int, TArrayDefaultAllocator> m_levelSmsVisArray;
};

EStream& operator<<(EStream& s, EIStaticSubModel* pD);
EStream& operator>>(EStream& s, EIStaticSubModel*& pD);
EFile& operator>>(EFile& s, EIStaticSubModel*& pD);

#endif
