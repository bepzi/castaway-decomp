#ifndef TARGET_GAME_INTERACTOR_BLUEPRINTGRID_H
#define TARGET_GAME_INTERACTOR_BLUEPRINTGRID_H

class ERC;
class ERShader;
namespace InteractorModule
{
    class GridSegment;
}
class cXObject;

namespace InteractorModule
{
    enum GridMode
    {
        kGridModeNormal = 0
    };

    class BluePrintGrid
    {
    public:
        static const int kNumColors = 7;
        static const unsigned char m_Colors[kNumColors][4];

    public:
        static void SetObjectInHand(cXObject* pObject)
        {
            m_pObjectInHand = pObject;
            m_bGridModeHasChanged = true;
        }
        BluePrintGrid();
        ~BluePrintGrid();
        void InitializeShader(ERShader* pShader, char* resourceName);
        void BuildTextures();
        void Draw(ERC* rc);

        static GridMode m_gridMode;
        static bool m_bGridModeHasChanged;
        static cXObject* m_pObjectInHand;
        static unsigned int m_Palette[kNumColors];

    private:
        int m_xSize;
        int m_ySize;
        int m_xCount;
        int m_yCount;
        int m_segmentCount;
        InteractorModule::GridSegment* m_gridSegments;
    };
} // namespace InteractorModule

namespace InteractorModule
{
    class GridSegment
    {
    public:
        ERShader* GetERShader() { return m_pShader; }
        GridSegment();
        ~GridSegment();

        int m_x0;
        int m_x1;
        int m_y0;
        int m_y1;

    private:
        ERShader* m_pShader;
    };
} // namespace InteractorModule

#endif
