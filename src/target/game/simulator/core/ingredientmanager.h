#ifndef TARGET_GAME_SIMULATOR_CORE_INGREDIENTMANAGER_H
#define TARGET_GAME_SIMULATOR_CORE_INGREDIENTMANAGER_H

#include "common/base/core/e_locstring.h"

struct CatalogToken;
class ELocString;
struct FoodResult;
class IngredientManager;
struct IngredientToken;
struct IngredientType;

class IngredientManager
{
public:
    static const int kTypesPerFoodResult = 4;

    IngredientManager();
    ~IngredientManager();
    bool GetIngredientTypes(const IngredientType** dst, size_t count) const;
    bool GetIngredientTokensOfType(short typeID, const IngredientToken** dst, size_t count) const;
    bool GetIngredientTokens(const IngredientToken** dst, size_t count) const;
    static int less_int16_t(const void* a, const void* b);
    static bool get_ingredient_type_array(const FoodResult* pFoodResult, short* types);
    static bool make_ingredient_type_array(short a, short b, short c, short d, short* types);
    const IngredientToken* FindIngredientToken(short id) const;
    const FoodResult* FindFoodResult(short id) const;
    const FoodResult* MixIngredients(short a, short b, short c, short d) const;
    int GetIngredientCount() { return m_IngredientCount; }

private:
    int m_IngredientCount;
    int m_FoodResultCount;
};

enum IngredientTypeID
{
    kIngredientTypeBerriesAndCitrus = 1,
    kIngredientTypeFruit = 2,
    kIngredientTypeGrainsAndNuts = 3,
    kIngredientTypeMeat = 4,
    kIngredientTypeLargeFish = 5,
    kIngredientTypeMediumFish = 6,
    kIngredientTypeSmallFish = 7,
    kIngredientTypeSpice = 8,
    kIngredientTypeVegetables = 9
};

struct IngredientType
{
    signed short m_ID;
    signed short m_Dummy1;
    ELocString m_Name;
    unsigned int m_IconID;
    unsigned int m_UnselectedIconID;
    int m_Dummy2;
};

struct FoodResult
{
    signed short m_ID;
    signed short m_Dummy1;
    IngredientType* m_IngredientType1;
    IngredientType* m_IngredientType2;
    IngredientType* m_IngredientType3;
    IngredientType* m_IngredientType4;
    signed short m_UnpreppedGS;
    signed short m_PrepCounterGS;
    signed short m_PrepProcessorGS;
    signed short m_UnprepCookedGS;
    signed short m_PrepCounterCookedGS;
    signed short m_PrepProcessorCookedGS;
    signed short m_BlendedGS;
    signed short m_Dummy2;
    ELocString m_UnpreppedName;
    ELocString m_PrepCounterName;
    ELocString m_PrepProcessorName;
    ELocString m_UnprepCookedName;
    ELocString m_PrepCounterCookedName;
    ELocString m_PrepProcessorCookedName;
    ELocString m_BlendedName;
    int m_Dummy3;
    int m_Dummy4;
};

struct IngredientToken
{
    bool GetName(ELocString& name) const;
    bool GetDescription(ELocString& desc) const;
    unsigned int GetLargeShaderSymbol() const;
    unsigned int GetSmallShaderSymbol() const;

    signed short m_ID;
    signed short m_Cost;
    IngredientType* m_Type;
    CatalogToken* m_CatalogToken;
    int m_HungerModifier;
    int m_EnergyModifier;
    int m_FunModifier;
    int m_BladderModifier;
    int m_UnlockLevel;
    int m_FoodComaEffect;
    int m_HealthyEffect;
    int m_DiureticEffect;
    int m_NauseaEffect;
    int m_AphrodesiacEffect;
    int m_StoreAvailability;
    int m_FoodColor;
    int m_Reserved3;
    int m_Reserved4;
};

IngredientManager* GetIngredientManager();

#endif
