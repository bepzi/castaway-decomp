#include "target/game/simulator/core/ingredientmanager.h"
#include "target/game/simulator/core/catalogtoken.h"
#include "common/engine/resource/e_rquickdata.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "common/engine/resource/qd_image.h"
#include <string.h>
#include <stdlib.h>
#include "target/game/assets/shaders.h"

IngredientManager* GetIngredientManager()
{
    static IngredientManager* spIngredientManager = NULL;
    if (spIngredientManager == NULL)
    {
        spIngredientManager = new IngredientManager;
    }
    return spIngredientManager;
}

IngredientManager::IngredientManager()
{
    const ERQTable<IngredientType>* pIngredientTypeTable;
    const ERQTable<IngredientToken>* pIngredientTable;
    const ERQTable<FoodResult>* pFoodResultTable;
    if (GetObjectFolder()->GetObjectsDatabase())
    {
        GetObjectFolder()->GetObjectsDatabase()->GetTable("IngredientType", &pIngredientTypeTable);
        GetObjectFolder()->GetObjectsDatabase()->GetTable("Ingredient", &pIngredientTable);
        m_IngredientCount = pIngredientTable->uNumRows;
        GetObjectFolder()->GetObjectsDatabase()->GetTable("FoodResult", &pFoodResultTable);
        m_FoodResultCount = pFoodResultTable->uNumRows;
    }
}

IngredientManager::~IngredientManager() {}

bool IngredientManager::GetIngredientTypes(const IngredientType** dst, size_t count) const
{
    const ERQTable<IngredientType>* pIngredientTypeTable;
    if (!dst)
    {
        return false;
    }

    if (!count)
    {
        return false;
    }

    memset(dst, 0, count * sizeof(*dst));
    GetObjectFolder()->GetObjectsDatabase()->GetTable("IngredientType", &pIngredientTypeTable);
    for (size_t i = 0; i < pIngredientTypeTable->uNumRows; i++)
    {
        if (i >= count)
        {
            break;
        }

        dst[i] = &pIngredientTypeTable->pData[i];
    }

    return true;
}

bool IngredientManager::GetIngredientTokensOfType(short typeID, const IngredientToken** dst, size_t count) const
{
    const ERQTable<IngredientToken>* pIngredientTable;
    if (!dst)
    {
        return false;
    }

    if (!count)
    {
        return false;
    }

    memset(dst, 0, count * sizeof(*dst));
    GetObjectFolder()->GetObjectsDatabase()->GetTable("Ingredient", &pIngredientTable);
    size_t found = 0;
    for (size_t i = 0; i < pIngredientTable->uNumRows && found < count; i++)
    {
        if (pIngredientTable->pData[i].m_Type->m_ID == typeID)
        {
            dst[found++] = &pIngredientTable->pData[i];
        }
    }

    return found > 0;
}

bool IngredientManager::GetIngredientTokens(const IngredientToken** dst, size_t count) const
{
    const ERQTable<IngredientToken>* pIngredientTable;
    if (!dst)
    {
        return false;
    }

    if (!count)
    {
        return false;
    }

    memset(dst, 0, count * sizeof(*dst));
    GetObjectFolder()->GetObjectsDatabase()->GetTable("Ingredient", &pIngredientTable);
    for (size_t i = 0; i < pIngredientTable->uNumRows && i < count; i++)
    {
        dst[i] = &pIngredientTable->pData[i];
    }

    return pIngredientTable->uNumRows <= count;
}

int IngredientManager::less_int16_t(const void* a, const void* b)
{
    signed short x = *(const signed short*)a;
    signed short y = *(const signed short*)b;
    if (x == y)
    {
        return 0;
    }
    return x < y ? -1 : 1;
}

bool IngredientManager::get_ingredient_type_array(const FoodResult* pFoodResult, short* types)
{
    types[0] = types[1] = types[2] = types[3] = 0;
    if (!pFoodResult)
    {
        return false;
    }

    if (pFoodResult->m_IngredientType1)
    {
        types[0] = pFoodResult->m_IngredientType1->m_ID;
    }
    if (pFoodResult->m_IngredientType2)
    {
        types[1] = pFoodResult->m_IngredientType2->m_ID;
    }
    if (pFoodResult->m_IngredientType3)
    {
        types[2] = pFoodResult->m_IngredientType3->m_ID;
    }
    if (pFoodResult->m_IngredientType4)
    {
        types[3] = pFoodResult->m_IngredientType4->m_ID;
    }

    qsort(types, kTypesPerFoodResult, sizeof(short), less_int16_t);
    return true;
}

bool IngredientManager::make_ingredient_type_array(short a, short b, short c, short d, short* types)
{
    if (!types)
    {
        return false;
    }

    types[0] = types[1] = types[2] = types[3] = 0;
    types[0] = a;
    if (types[0] != b)
    {
        types[1] = b;
    }
    if (types[0] != c && types[1] != c)
    {
        types[2] = c;
    }
    if (types[0] != d && types[1] != d && types[2] != d)
    {
        types[3] = d;
    }

    qsort(types, kTypesPerFoodResult, sizeof(short), less_int16_t);
    return true;
}

const IngredientToken* IngredientManager::FindIngredientToken(short id) const
{
    const ERQTable<IngredientToken>* pIngredientTable;
    GetObjectFolder()->GetObjectsDatabase()->GetTable("Ingredient", &pIngredientTable);
    for (size_t index = 0; index < pIngredientTable->uNumRows; index++)
    {
        const IngredientToken& currToken = pIngredientTable->pData[index];
        if (currToken.m_ID == id)
        {
            return &currToken;
        }
    }

    return NULL;
}

const FoodResult* IngredientManager::FindFoodResult(short id) const
{
    const ERQTable<FoodResult>* pFoodResultTable;
    GetObjectFolder()->GetObjectsDatabase()->GetTable("FoodResult", &pFoodResultTable);
    size_t count = pFoodResultTable->uNumRows;
    for (size_t index = 0; index < count; index++)
    {
        if (pFoodResultTable->pData[index].m_ID == id)
        {
            return &pFoodResultTable->pData[index];
        }
    }

    return NULL;
}

const FoodResult* IngredientManager::MixIngredients(short a, short b, short c, short d) const
{
    signed short input[kTypesPerFoodResult] = { 0, 0, 0, 0 };
    const ERQTable<FoodResult>* pFoodResultTable;
    size_t count;
    signed short foodingtypes[kTypesPerFoodResult];

    if (make_ingredient_type_array(a, b, c, d, input))
    {
        GetObjectFolder()->GetObjectsDatabase()->GetTable("FoodResult", &pFoodResultTable);
        count = pFoodResultTable->uNumRows;
        for (size_t index = 0; index < count; index++)
        {
            const FoodResult* pFoodResult = &pFoodResultTable->pData[index];
            get_ingredient_type_array(pFoodResult, foodingtypes);
            if (input[0] == foodingtypes[0] && input[1] == foodingtypes[1] && input[2] == foodingtypes[2] &&
                input[3] == foodingtypes[3])
            {
                return pFoodResult;
            }
        }
    }

    return NULL;
}

bool IngredientToken::GetName(ELocString& name) const
{
    if (m_CatalogToken)
    {
        name = m_CatalogToken->m_Name;
        return true;
    }
    return false;
}

bool IngredientToken::GetDescription(ELocString& desc) const
{
    if (m_CatalogToken)
    {
        desc = m_CatalogToken->m_Desc;
        return true;
    }
    return false;
}

unsigned int IngredientToken::GetLargeShaderSymbol() const
{
    if (m_CatalogToken)
    {
        if (m_CatalogToken->m_LargeIconID)
        {
            return m_CatalogToken->m_LargeIconID;
        }
        if (m_CatalogToken->m_SmallIconID)
        {
            return m_CatalogToken->m_SmallIconID;
        }
    }

    return kShader_rel_friend;
}

unsigned int IngredientToken::GetSmallShaderSymbol() const
{
    if (m_CatalogToken)
    {
        if (m_CatalogToken->m_SmallIconID)
        {
            return m_CatalogToken->m_SmallIconID;
        }
        if (m_CatalogToken->m_LargeIconID)
        {
            return m_CatalogToken->m_LargeIconID;
        }
    }

    return kShader_rel_friend;
}
