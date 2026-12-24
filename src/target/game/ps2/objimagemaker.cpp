#include "target/game/ps2/objimagemaker.h"
#include "common/base/core/e_filesystem.h"
#include "common/base/core/e_mat4.h"
#include "common/base/stdio/ea_printf.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/utility/tgawriter.h"
#include "target/game/global.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/simulator/qdata/resdata.h"
#include "target/game/ui/core/callback.hpp"
#include "target/game/unlockdisplay.h"
#include <stdio.h>
#include <string.h>

static const int kHeaderImageType = 2;
static const int kHeaderWidth = 12;
static const int kHeaderHeight = 14;
static const int kHeaderBits = 16;
static const int kHeaderDescriptor = 17;
static const int kBitsPerPixel = 32;
static const int kAlphaBits = 8;
static const unsigned int kChannelMask = 0x000000FF;
static const int kGreenShift = 8;
static const int kBlueShift = 16;
static const float kStickThreshold = 0.5f;
static const float kTextSize = 15.0f;
static const float kTextLeft = 0.05f;
static const float kTextTop = 0.05f;
static const float kLineHeight = 0.04f;

static bool s_bAutomatic = false;
static int s_iFirstObject = 0;
static int s_iFramesPerShot = 5;
static int s_iFirstCamera = 0;
static CBFunctor0 s_doneCallback;

ObjImageMaker::ObjImageMaker(const CBFunctor0& doneCallback)
    : m_pImageDir("/QSHADERS/")
    , m_ambientColor(0.3f, 0.3f, 0.3f)
    , m_iImageWidth(128)
    , m_iImageHeight(128)
    , m_iObject(0)
    , m_iCamera(0)
    , m_iColor(0)
    , m_iShot(0)
    , m_iFrame(0)
    , m_pDisplay(NULL)
    , m_pUnknown172(NULL)
    , m_state(kState_Loading)
    , m_pSelector(NULL)
    , m_iNumLoaded(0)
    , m_pTemplateTDF(NULL)
    , m_pTemplateSDF(NULL)
    , m_iTextureNamePos(0)
    , m_pTemplateXSF(NULL)
{
    m_cameraDirs[0] = "Cam1/";
    m_cameraDirs[1] = "Cam2/";
    m_cameraDirs[2] = "Cam3/";
    m_cameraDirs[3] = "Cam4/";
    m_shotNames[0] = "shot1.tga";
    m_shotNames[1] = "shot2.tga";

    m_cameraPos[0] = EVec3(-0.25f, -0.25f, 0.125f);
    m_cameraPos[1] = EVec3(0.25f, -0.25f, 0.125f);
    m_cameraPos[2] = EVec3(0.25f, 0.25f, 0.125f);
    m_cameraPos[3] = EVec3(-0.25f, 0.25f, 0.125f);
    m_dirLightColors[0] = EVec3(0.95f, 0.847f, 0.712f);
    m_dirLightColors[1] = EVec3(0.618f, 0.618f, 0.786f);
    m_dirLightColors[2] = EVec3(0.843f, 0.843f, 0.999f);

    m_fBoxLeft = 0.0f;
    m_fBoxTop = 0.0f;
    m_fBoxRight = (float)m_iImageWidth / _pGfx->GetScreenXSize();
    m_fBoxBottom = (float)m_iImageHeight / _pGfx->GetScreenYSize();

    int iNumPixels = m_iImageWidth * m_iImageHeight;
    for (int i = 0; i < kNumShots; i++)
    {
        m_pShotPixels[i] = new unsigned int[iNumPixels];
    }

    m_iNumSelectors = GetObjectFolder()->CountSelectors();
    m_filterId =
        _pCtrlMan->GetController(0)->AddFilter(E_BTN_ALL_MASK, "ObjImageMaker", EController::kDefaultFilterPriority);
    s_doneCallback = doneCallback;
}

void ObjImageMaker::GetImageDir(char* szDir) const
{
    strcpy(szDir, "host0:");
    strcat(szDir, m_pImageDir);
    strcat(szDir, m_cameraDirs[m_iCamera]);
}

bool ObjImageMaker::LoadNextObject()
{
    m_pSelector = GetObjectFolder()->GetNextSelector(m_pSelector);
    if (m_pSelector == NULL)
    {
        return false;
    }
    m_iNumLoaded++;

    const ResData* pResData = m_pSelector->GetDefinition()->pResData;
    if (pResData == NULL || pResData->objectStates.size() == 0)
    {
        return true;
    }

    char szName[kMaxNameLength];
    strcpy(szName, m_pSelector->GetName());
    if (szName[0] == 0)
    {
        Sprintf(szName, "%d", m_pSelector->GetGUID());
    }

    ObjectEntry entry;
    const ObjAnimDef& animDef = *pResData->objectStates.begin();
    entry.definition.characterID = pResData->eorcharacterID;
    entry.definition.modelID = animDef.GetModelID();
    entry.definition.animationID = animDef.GetAnimationID();
    entry.definition.next = NULL;
    entry.shaderId = pResData->eorQueueShaderID;
    m_vertTrans.push_back(pResData->fVertTrans);
    entry.pName = new char[strlen(szName) + 1];
    strcpy(entry.pName, szName);

    if (entry.shaderId != 0)
    {
        strcpy(szName, _shaderman.GetResName(entry.shaderId));
        if (szName[0] == 0)
        {
            strcpy(szName, "NOQSHADNAME");
            Sprintf(szName + strlen(szName), "_%04d", m_objects.size());
        }
    }
    else
    {
        strcpy(szName, "NOQID");
        Sprintf(szName + strlen(szName), "_%04d_", m_objects.size());
        strcat(szName, entry.pName);
    }
    entry.pFileName = new char[strlen(szName) + 1];
    strcpy(entry.pFileName, szName);

    int iNumColors = 1;
    if (entry.shaderId != 0)
    {
        ERShader* pShader = _shaderman.AddRef(entry.shaderId, NULL, 0);
        if (pShader->SupportsMultiShaderStates())
        {
            iNumColors = kNumColors;
        }
        pShader->DelRef();
    }

    m_objects.push_back(entry);
    int iGuid = m_pSelector->GetGUID();
    m_guids.push_back(iGuid);
    m_colorCounts.push_back(iNumColors);
    return true;
}

ObjImageMaker::~ObjImageMaker()
{
    for (int i = 0; i < (int)m_objects.size(); i++)
    {
        delete[] m_objects[i].pName;
        delete[] m_objects[i].pFileName;
    }

    delete m_pUnknown172;
    delete m_pDisplay;
    delete[] m_pTemplateXSF;
    delete[] m_pTemplateSDF;
    delete[] m_pTemplateTDF;
}

void ObjImageMaker::Update()
{
    switch (m_state)
    {
        case kState_Loading:
            if (!LoadNextObject())
            {
                m_state = LoadTemplates() ? kState_Interactive : kState_Done;
                ShowObject();
            }
            break;
        case kState_Interactive:
            UpdateInput();
            break;
        case kState_Shooting:
            UpdateShots();
            break;
        case kState_Done:
            _pCtrlMan->GetController(0)->RemoveFilter(m_filterId);
            s_doneCallback();
            return;
    }

    if (m_pDisplay != NULL)
    {
        m_pDisplay->Update();
    }
}

void ObjImageMaker::UpdateInput()
{
    EController* pCtrl = _pCtrlMan->GetController(0);
    if (pCtrl->StickMoved(E_STICK_LEFT, kStickThreshold, m_filterId))
    {
        int iNumObjects = m_objects.size();
        int iStep = (pCtrl->GetStick(E_STICK_LEFT, E_STICK_AXIS_X, m_filterId) > 0.0f) ? 1 : iNumObjects - 1;
        SetCurrent((m_iObject + iStep) % iNumObjects, m_iCamera, 0, 0);
        ShowObject();
    }
    if (pCtrl->StickMoved(E_STICK_RIGHT, kStickThreshold, m_filterId))
    {
        int iNumColors = m_colorCounts[m_iObject];
        int iStep = (pCtrl->GetStick(E_STICK_RIGHT, E_STICK_AXIS_X, m_filterId) > 0.0f) ? 1 : iNumColors - 1;
        SetCurrent(m_iObject, m_iCamera, (m_iColor + iStep) % iNumColors, 0);
        ShowObject();
    }
    if (pCtrl->GetBtnPressed(E_BTN_DPAD_LEFT, m_filterId))
    {
        SetCurrent(m_iObject, (m_iCamera + kNumCameras - 1) % kNumCameras, m_iColor, 0);
        ShowObject();
    }
    if (pCtrl->GetBtnPressed(E_BTN_DPAD_RIGHT, m_filterId))
    {
        SetCurrent(m_iObject, (m_iCamera + 1) % kNumCameras, m_iColor, 0);
        ShowObject();
    }

    if (pCtrl->GetBtnPressed(E_BTN_SELECT, m_filterId))
    {
        StartShooting(true);
    }
    else if (pCtrl->GetBtnPressed(E_BTN_A, m_filterId))
    {
        StartShooting(false);
    }
}

void ObjImageMaker::ShowObject()
{
    ObjectEntry& entry = m_objects[m_iObject];
    delete m_pDisplay;
    m_pDisplay = new CUnlockDisplay();
    m_pDisplay->SetupForObject(&entry.definition, EVec3(0.0f, 0.0f, m_vertTrans[m_iObject]), EVec3(0.0f, 0.0f, 0.0f),
                               EVec3(0.0f, 0.0f, 0.0f));
    m_pDisplay->SetDisplayBox(m_fBoxLeft, m_fBoxTop, m_fBoxRight, m_fBoxBottom);
    m_pDisplay->ManualCameraPos(m_cameraPos[m_iCamera].x, m_cameraPos[m_iCamera].y, m_cameraPos[m_iCamera].z);
    m_pDisplay->SetAmbientLight(m_ambientColor.x, m_ambientColor.y, m_ambientColor.z);
    for (int i = 0; i < kNumDirLights; i++)
    {
        m_pDisplay->SetDirectLight(m_dirLightColors[i].x, m_dirLightColors[i].y, m_dirLightColors[i].z, i);
    }
    m_pDisplay->SetMultiColorNumber(m_iColor);
}

void ObjImageMaker::UpdateShots()
{
    m_iFrame++;
    if (m_iFrame < s_iFramesPerShot)
    {
        return;
    }

    m_iFrame = 0;
    TakeShot(m_iShot);
    m_iShot++;
    if (m_iShot < kNumShots)
    {
        return;
    }

    m_iShot = 0;
    SaveImage();
    if (!s_bAutomatic)
    {
        m_state = kState_Interactive;
    }
    else if (SelectNext())
    {
        ShowObject();
    }
    else
    {
        m_state = kState_Done;
    }
}

void ObjImageMaker::Draw(ERC* prc)
{
    if (m_state == kState_Loading)
    {
        DrawLoading(prc);
        return;
    }

    _globals.m_pWhiteShader->Select(prc, 0);
    prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f),
              (m_iShot == 0) ? EVec4(0.0f, 0.0f, 0.0f, 1.0f) : EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
    if (m_pDisplay != NULL)
    {
        m_pDisplay->Draw(prc);
    }

    if (m_state == kState_Interactive)
    {
        DrawHelp(prc);
    }
}

void ObjImageMaker::DrawHelp(ERC* prc)
{
    _globals.m_pFont->Select(prc);
    _globals.m_pFont->SetSize(kTextSize, 1.0f, true);
    _globals.m_pFont->SetColor(EVec4(1.0f, 1.0f, 1.0f, 1.0f));

    char szText[kMaxNameLength];
    int iLine = 0;
    Sprintf(szText, "LAnlg -> Obj %d: %s", m_iObject, m_objects[m_iObject].pName);
    DrawLine(prc, szText, iLine++);
    Sprintf(szText, "DPAD L/R -> Cam %d", m_iCamera);
    DrawLine(prc, szText, iLine++);
    Sprintf(szText, "RAnlg -> Color %d", m_iColor);
    DrawLine(prc, szText, iLine++);
    DrawLine(prc, "Press SELECT for automatic mode", iLine++);
    DrawLine(prc, "Press O to take picture", iLine++);
}

void ObjImageMaker::GetImageName(char* szName, int iColor) const
{
    char szColor[kMaxNumberLength];
    strcpy(szName, m_objects[m_iObject].pFileName);
    if (iColor > 0)
    {
        Sprintf(szColor, "_color_%d", iColor);
        strcat(szName, szColor);
    }
}

void ObjImageMaker::SaveImage()
{
    char szPath[kMaxPathLength];
    GetImageDir(szPath);
    GetImageName(szPath + strlen(szPath), m_iColor);
    strcat(szPath, ".tga");
    WriteTGA(szPath);
    WriteShaderFiles();
}

void ObjImageMaker::TakeShot(int iShot)
{
    char szPath[kMaxPathLength];
    GetImageDir(szPath);
    strcat(szPath, m_objects[m_iObject].pFileName);
    Sprintf(szPath + strlen(szPath), "_%02d_", m_iColor);
    strcat(szPath, m_shotNames[iShot]);
    _pGfx->GetScreenShot(szPath);
    GrabShot(iShot);
}

void ObjImageMaker::DrawLoading(ERC* prc)
{
    char szText[kMaxNameLength];
    Sprintf(szText, "Loading %d / %d", m_iNumLoaded, m_iNumSelectors);
    _globals.m_pFont->Select(prc);
    _globals.m_pFont->SetSize(kTextSize, 1.0f, true);
    _globals.m_pFont->SetColor(EVec4(1.0f, 1.0f, 1.0f, 1.0f));
    DrawLine(prc, szText, 0);
}

void ObjImageMaker::DrawLine(ERC* prc, const char* szText, int iLine)
{
    _globals.m_pFont->Draw(prc, szText, EVec2(kTextLeft, kTextTop + kLineHeight * iLine), E_FAX_LEFT, E_FAY_TOP, NULL,
                           NULL, E_MATTYPE_APPLYCHAR, NULL, true);
}

int ObjImageMaker::GetGuid(int iObject) const { return m_guids[iObject]; }

void ObjImageMaker::SetCurrent(int iObject, int iCamera, int iColor, int iShot)
{
    m_iObject = iObject;
    m_iCamera = iCamera;
    m_iColor = iColor;
    m_iShot = iShot;
}

void ObjImageMaker::StartShooting(bool bAutomatic)
{
    if (bAutomatic)
    {
        SetCurrent(s_iFirstObject, s_iFirstCamera, 0, 0);
        ShowObject();
    }
    s_bAutomatic = bAutomatic;
    m_state = kState_Shooting;
}

bool ObjImageMaker::SelectNext()
{
    int iObject = m_iObject;
    int iCamera = m_iCamera;
    int iColor = m_iColor + 1;
    if (iColor >= m_colorCounts[iObject])
    {
        iColor = 0;
        iCamera++;
    }
    if (iCamera >= kNumCameras)
    {
        iCamera = 0;
        iObject++;
    }
    if (iObject >= (int)m_objects.size())
    {
        return false;
    }

    SetCurrent(iObject, iCamera, iColor, 0);
    return true;
}

void ObjImageMaker::GrabShot(int iShot)
{
    int iSize = m_iImageWidth * m_iImageHeight * sizeof(unsigned int);
    _pGfx->GrabFrameBufferChunk32(0, 0, m_iImageWidth, m_iImageHeight, m_pShotPixels[iShot], &iSize);
}

bool ObjImageMaker::WriteTGA(const char* szFileName)
{
    unsigned char footer[TGA_INFO::kFooterSize] = { 0,   0,   0,   0,   0,   0,   0,   0,   'T', 'R', 'U', 'E', 'V',
                                                    'I', 'S', 'I', 'O', 'N', '-', 'X', 'F', 'I', 'L', 'E', '.', 0 };

    FILE* pFile = fopen(szFileName, "w");
    if (pFile == NULL)
    {
        return false;
    }

    unsigned char header[TGA_INFO::kHeaderSize];
    memset(header, 0, sizeof(header));
    header[kHeaderImageType] = TGA_INFO::kImageTypeTrueColor;
    header[kHeaderWidth] = m_iImageWidth;
    header[kHeaderWidth + 1] = m_iImageWidth >> 8;
    header[kHeaderHeight] = m_iImageHeight;
    header[kHeaderHeight + 1] = m_iImageHeight >> 8;
    header[kHeaderBits] = kBitsPerPixel;
    header[kHeaderDescriptor] = kAlphaBits;
    fwrite(header, 1, sizeof(header), pFile);

    for (int y = m_iImageHeight - 1; y >= 0; y--)
    {
        const unsigned int* pColor = m_pShotPixels[0] + y * m_iImageWidth;
        const unsigned int* pWhite = m_pShotPixels[1] + y * m_iImageWidth;
        for (int x = 0; x < m_iImageWidth; x++)
        {
            unsigned int color = pColor[x];
            unsigned int white = pWhite[x];
            unsigned int red = color & kChannelMask;
            unsigned int blue = (color >> kBlueShift) & kChannelMask;
            unsigned int alpha = kChannelMask - ((white & kChannelMask) - red);

            unsigned char pixel[sizeof(unsigned int)];
            pixel[0] = blue;
            pixel[1] = color >> kGreenShift;
            pixel[2] = red;
            pixel[3] = alpha;
            fwrite(pixel, 1, sizeof(pixel), pFile);
        }
    }

    fwrite(footer, 1, sizeof(footer), pFile);
    fclose(pFile);
    return true;
}

static void WriteText(FILE* pFile, const char* szText) { fwrite(szText, 1, strlen(szText), pFile); }

void ObjImageMaker::WriteShaderFiles()
{
    char szPath[kMaxPathLength];
    char szName[kMaxNameLength];
    const char* pFileName = m_objects[m_iObject].pFileName;
    int iNumColors = m_colorCounts[m_iObject];
    FILE* pFile;

    for (int iColor = 0; iColor < iNumColors; iColor++)
    {
        GetImageName(szName, iColor);

        GetImageDir(szPath);
        strcat(szPath, szName);
        strcat(szPath, ".tdf");
        pFile = fopen(szPath, "w");
        if (pFile != NULL)
        {
            WriteText(pFile, m_pTemplateTDF);
            fclose(pFile);
        }

        GetImageDir(szPath);
        strcat(szPath, szName);
        strcat(szPath, ".sdf");
        pFile = fopen(szPath, "w");
        if (pFile != NULL)
        {
            fwrite(m_pTemplateSDF, 1, m_iTextureNamePos, pFile);
            WriteText(pFile, "TextureName0=");
            WriteText(pFile, pFileName);
            if (iColor > 0)
            {
                WriteText(pFile, "_color_");
                fprintf(pFile, "%d", iColor);
            }
            WriteText(pFile, strchr(m_pTemplateSDF + m_iTextureNamePos, '\r'));
            fclose(pFile);
        }
    }

    if (iNumColors == 1)
    {
        return;
    }

    GetImageDir(szPath);
    strcat(szPath, pFileName);
    strcat(szPath, ".xsf");
    pFile = fopen(szPath, "w");
    if (pFile != NULL)
    {
        WriteText(pFile, m_pTemplateXSF);
        for (int iColor = 0; iColor < iNumColors; iColor++)
        {
            GetImageName(szName, iColor);
            fprintf(pFile, "ShaderState%d=%d\r\n", iColor, iColor);
            fprintf(pFile, "ShaderFile%d=", iColor);
            WriteText(pFile, szName);
            WriteText(pFile, "\r\n");
        }
        fclose(pFile);
    }
}

bool ObjImageMaker::LoadTemplates()
{
    char szPath[kMaxPathLength];
    strcpy(szPath, "host0:");
    strcat(szPath, m_pImageDir);
    int iDirLength = strlen(szPath);

    strcpy(szPath + iDirLength, "template.tdf");
    FILE* pFile = efopen(szPath, "r");
    if (pFile == NULL)
    {
        return false;
    }
    m_pTemplateTDF = ReadText(pFile);
    efclose(pFile);

    strcpy(szPath + iDirLength, "template.sdf");
    pFile = efopen(szPath, "r");
    if (pFile == NULL)
    {
        return false;
    }
    m_pTemplateSDF = ReadText(pFile);
    efclose(pFile);
    m_iTextureNamePos = strstr(m_pTemplateSDF, "TextureName0") - m_pTemplateSDF;

    strcpy(szPath + iDirLength, "template.xsf");
    pFile = efopen(szPath, "r");
    if (pFile == NULL)
    {
        return false;
    }
    m_pTemplateXSF = ReadText(pFile);
    efclose(pFile);
    return true;
}

char* ObjImageMaker::ReadText(FILE* pFile)
{
    efseek(pFile, 0, SEEK_END);
    int iLength = eftell(pFile);
    efseek(pFile, 0, SEEK_SET);

    char* pText = new char[iLength + 1];
    efread(pText, 1, iLength, pFile);
    pText[iLength] = 0;
    return pText;
}
