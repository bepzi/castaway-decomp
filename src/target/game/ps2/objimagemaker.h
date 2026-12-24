#ifndef TARGET_GAME_PS2_OBJIMAGEMAKER_H
#define TARGET_GAME_PS2_OBJIMAGEMAKER_H

#include <EASTL/vector.h>
#include <stdio.h>
#include "common/base/core/e_vec3.h"
#include "target/game/objectdefinition.h"

class CBFunctor0;
class CUnlockDisplay;
class EMat4;
class ERC;
class ObjSelector;

class ObjImageMaker
{
public:
    static const int kNumCameras = 4;
    static const int kNumDirLights = 3;
    static const int kNumColors = 4;
    static const int kNumShots = 2;
    static const int kMaxNumberLength = 32;
    static const int kMaxNameLength = 64;
    static const int kMaxPathLength = 128;

    enum State
    {
        kState_Loading,
        kState_Interactive,
        kState_Shooting,
        kState_Done
    };

public:
    virtual ~ObjImageMaker();
    ObjImageMaker(const CBFunctor0& doneCallback);
    void GetImageDir(char* szDir) const;
    bool LoadNextObject();
    void Update();
    void UpdateInput();
    void UpdateShots();
    void Draw(ERC* prc);
    static void DrawLine(ERC* prc, const char* szText, int iLine);
    void DrawHelp(ERC* prc);
    void DrawLoading(ERC* prc);
    void ShowObject();
    void SetCurrent(int iObject, int iCamera, int iColor, int iShot);
    void StartShooting(bool bAutomatic);
    bool SelectNext();
    void TakeShot(int iShot);
    void GrabShot(int iShot);
    void GetImageName(char* szName, int iColor) const;
    int GetGuid(int iObject) const;
    void SaveImage();
    bool WriteTGA(const char* szFileName);
    void WriteShaderFiles();
    bool LoadTemplates();
    static char* ReadText(FILE* pFile);

private:
    struct ObjectEntry
    {
        ObjectDefinition definition;
        char* pName;
        char* pFileName;
        unsigned int shaderId;
    };

    const char* m_pImageDir;
    const char* m_cameraDirs[kNumCameras];
    const char* m_shotNames[kNumShots];
    EVec3 m_cameraPos[kNumCameras];
    EVec3 m_dirLightColors[kNumDirLights];
    EVec3 m_ambientColor;
    int m_iImageWidth;
    int m_iImageHeight;
    int m_iObject;
    int m_iCamera;
    int m_iColor;
    float m_fBoxLeft;
    float m_fBoxTop;
    float m_fBoxRight;
    float m_fBoxBottom;
    int m_iShot;
    int m_iFrame;
    CUnlockDisplay* m_pDisplay;
    EMat4* m_pUnknown172;
    State m_state;
    unsigned int m_filterId;
    ObjSelector* m_pSelector;
    int m_iNumSelectors;
    int m_iNumLoaded;
    eastl::vector<int> m_guids;
    eastl::vector<int> m_colorCounts;
    char* m_pTemplateTDF;
    char* m_pTemplateSDF;
    int m_iTextureNamePos;
    char* m_pTemplateXSF;
    unsigned int* m_pShotPixels[kNumShots];
    eastl::vector<ObjectEntry> m_objects;
    eastl::vector<float> m_vertTrans;
};

#endif
