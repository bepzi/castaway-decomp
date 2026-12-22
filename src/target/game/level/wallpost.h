#ifndef TARGET_GAME_LEVEL_WALLPOST_H
#define TARGET_GAME_LEVEL_WALLPOST_H

#include "target/game/level/e_midlotinstance.h"
#include "common/base/e_standard_macros.h"

class E3DWindow;
class EBound3;
class ERLevel;
class EVec3;
class WallPostInstance;
class cXObject;

class WallPostStorage
{
public:
    virtual ~WallPostStorage() { Deallocate(); }
    WallPostStorage() : m_xOffset(0), m_yOffset(0), m_xSize(0), m_ySize(0), m_DataSize(0), m_Data(NULL) {}
    unsigned char GetXSize() const { return m_xOffset + m_xSize; }
    unsigned char GetYSize() const { return m_yOffset + m_ySize; }
    unsigned int Index(unsigned char x, unsigned char y) const
    {
        y = y - m_yOffset;
        x = x - m_xOffset;
        return x + y * m_xSize;
    }
    WallPostInstance* Get(unsigned char x, unsigned char y) const
    {
        if (m_xOffset <= x && x < GetXSize() && m_yOffset <= y && y < GetYSize())
        {
            return m_Data[Index(x, y)];
        }
        return NULL;
    }

    void Set(unsigned char x, unsigned char y, WallPostInstance* value)
    {
        if (m_xOffset <= x && x < GetXSize() && m_yOffset <= y && y < GetYSize())
        {
            m_Data[Index(x, y)] = value;
        }
    }

    void Allocate()
    {
        if (m_xSize && m_ySize)
        {
            m_xSize++;
            m_ySize++;
        }

        m_DataSize = m_xSize * m_ySize;
        if (!m_DataSize)
        {
            return;
        }

        m_Data = new WallPostInstance*[m_DataSize];
        for (unsigned int i = 0; i < m_DataSize; i++)
        {
            m_Data[i] = NULL;
        }
    }

    void Deallocate()
    {
        if (m_Data)
        {
            SAFE_DELETE_ARR(m_Data);
        }
        m_xOffset = 0;
        m_yOffset = 0;
        m_xSize = 0;
        m_ySize = 0;
        m_DataSize = 0;
    }

    unsigned char m_xOffset;
    unsigned char m_yOffset;
    unsigned char m_xSize;
    unsigned char m_ySize;
    unsigned short m_DataSize;
    WallPostInstance** m_Data;
};

class WallPostCollection : public WallPostStorage
{
public:
    enum PostHeight
    {
        kPostFence = 0,
        kPostWall = 1,
        kPostRoof = 2,

        kPostHeightCount
    };
    enum PostStyle
    {
        kPostMakeshift = 0,
        kPostSurvival = 1,
        kPostDurable = 2,
        kPostStylish = 3,

        kPostStyleCount
    };

public:
    virtual ~WallPostCollection() { Deallocate(); }
    WallPostCollection() : m_pLevel(NULL), m_Initialized(false) {}
    void Initialize();
    void Deallocate();
    void Update();
    void SetPost(const EVec3& pos,
                 WallPostCollection::PostHeight requestedHeight,
                 WallPostCollection::PostStyle requestedStyle,
                 cXObject* obj);
    static void FindRoofBounds(cXObject* obj, EBound3& bounds);
    static void FindWallBounds(cXObject* obj, EBound3& bounds);
    void UpdateWallPosts(cXObject* pDeletedObject);

    ERLevel* m_pLevel;

private:
    unsigned int m_WallPostResId[kPostHeightCount][kPostStyleCount];
    bool m_Initialized;
};

class WallPostInstance : public EMidLotInstance
{
public:
    virtual unsigned int VisibilityTest(E3DWindow& win);
    virtual ~WallPostInstance() {}
    WallPostInstance(WallPostCollection::PostHeight height, WallPostCollection::PostStyle style, ERLevel* pLevel)
        : EMidLotInstance(&m_MidLotData, EMidLotInstance::kGenericObject)
    {
        m_Height = height;
        m_Style = style;
        m_pLevel = pLevel;
    }
    WallPostCollection::PostHeight GetHeight() { return m_Height; }
    WallPostCollection::PostStyle GetStyle() { return m_Style; }
    void SetStyle(WallPostCollection::PostStyle style) { m_Style = style; }

    MidLotObject m_MidLotData;
    cXObject* m_pObject;

private:
    WallPostCollection::PostHeight m_Height;
    WallPostCollection::PostStyle m_Style;
};

#endif
