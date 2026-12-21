#ifndef TARGET_GAME_INTERACTOR_INTERACTORRESOURCESET_H
#define TARGET_GAME_INTERACTOR_INTERACTORRESOURCESET_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/engine/core/e_ordertabledata.h"
#include "target/game/compact_map.h"

class EOrderTableData;
class ERModel;
class ERShader;
class ERTexture;

namespace InteractorModule
{
    class InteractorResourceSet
    {
    public:
        InteractorResourceSet();
        ~InteractorResourceSet();
        bool AddModel(unsigned int modelId);
        bool RemoveModel(unsigned int modelId);
        ERModel* GetModel(unsigned int modelId);
        bool AddShader(unsigned int shaderId);
        bool RemoveShader(unsigned int shaderId);
        ERShader* GetShader(unsigned int shaderId);
        bool AddTexture(unsigned int textureId);
        bool RemoveTexture(unsigned int textureId);
        ERTexture* GetTexture(unsigned int textureId);
        void ClearSet();
        void AddOrderTableData(const EOrderTableData& data);
        EOrderTableData* GetOrderTableData(unsigned int tableId);
        eastl::vector<EOrderTableData, eastl::allocator>& GetOrderTableDataSet();

    private:
        simstd::compact_map<unsigned int, ERModel*, eastl::less<unsigned int>, eastl::allocator> m_ModelResourceMap;
        simstd::compact_map<unsigned int, ERShader*, eastl::less<unsigned int>, eastl::allocator> m_ShaderResourceMap;
        simstd::compact_map<unsigned int, ERTexture*, eastl::less<unsigned int>, eastl::allocator> m_TextureResourceMap;
        eastl::vector<unsigned int, eastl::allocator> m_ModelLoadRequestSet;
        eastl::vector<unsigned int, eastl::allocator> m_ShaderLoadRequestSet;
        eastl::vector<unsigned int, eastl::allocator> m_TextureLoadRequestSet;
        eastl::vector<EOrderTableData, eastl::allocator> m_DrawOrderTableDataSet;
    };
} // namespace InteractorModule

#endif
