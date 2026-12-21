#include "target/game/ui/targets/hutio.h"
#include "common/base/core/e_debug.h"

#include "target/game/interactor/interactor.h"
#include "target/game/simulator/core/ctilept.h"
#include "common/base/core/e_vec3.h"
#include "target/game/interactor/objectmanipulator.h"
#include "target/game/interactor/interactorinputmanager.h"

#include "target/game/interactor/hutplacemanipulator.h"
#include "target/game/assets/samples.h"
#include "common/base/e_standard_macros.h"

InteractorModule::HutPlaceManipulator::CallbackData::CallbackData()
{
    m_RestartPlacement = false;
    m_ObjSelectorGUID = 0;
    m_PlacedObject = NULL;
}

InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams::HutPlaceManipulatorParams()
    : m_ObjectGUID(0), m_ColorIndex(0), m_bSetDirection(false), m_Direction(0), m_AllowCancel(true)
{ type = InteractorModule::HUT_PLACE_MANIPULATOR; }

InteractorModule::HutPlaceManipulator::HutPlaceManipulator() {}

InteractorModule::HutPlaceManipulator::~HutPlaceManipulator() {}

void InteractorModule::HutPlaceManipulator::Update(float deltaT)
{
    ObjectManipulator::Update(deltaT);
    cXObject* pSavedObject = m_PlacementObject.GetObjectInHand();
    if (pSavedObject)
    {
        FTilePt fTilePt(pSavedObject->GetLocation());
        CTilePt cTilePt(fTilePt, 1);
        int h_x2 = m_params.m_pHutRecipe->m_sizeX / 2;
        int h_y2 = m_params.m_pHutRecipe->m_sizeY / 2;
        cTilePt -= CTilePt(h_x2, h_y2, 0);
        signed short dir = pSavedObject->GetData(cXObject::kObjDataDirection);
        static signed short lastPlacementDir = -1;
        if (cTilePt == m_params.m_cTilePtLastPlace && lastPlacementDir == dir)
        {
            return;
        }
        lastPlacementDir = dir;
        pSavedObject->Pickup();
        if (m_params.m_pHutio->IsHutPlacementObjectInBounds(m_params.m_pHutRecipe, cTilePt, dir))
        {
            m_params.m_pHutio->SetObjectInHand(GetPlacementObject().GetObjectInHand());
            m_params.m_pHutio->PlaceHutPlacementObject(m_params.m_pHutRecipe, cTilePt, dir);
            m_params.m_cTilePtLastPlace = cTilePt;
        }
        else
        {
            CTilePt oob(cTilePt);
            EVec2 w((float)GetFixedWorld()->GetXSize(), (float)GetFixedWorld()->GetYSize());
            EVec2 c = w / 2.0f;
            EVec2 p((float)(h_x2 + cTilePt.GetX()), (float)(h_y2 + cTilePt.GetY()));
            EVec2 d = p - c;
            EVec2 n(d);
            n.Normalize();
            float len = d.Mag() - 1.0f;
            bool found = false;
            while (len > 0.0f && !found)
            {
                EVec2 t = n * len;
                t += c;
                CTilePt tp((int)t.x - h_x2, (int)t.y - h_y2, 0);
                if (m_params.m_pHutio->IsHutPlacementObjectInBounds(m_params.m_pHutRecipe, tp, dir))
                {
                    found = true;
                    m_params.m_pHutio->PlaceHutPlacementObject(m_params.m_pHutRecipe, tp, dir);
                    m_params.m_cTilePtLastPlace = tp;
                }
                len -= 1.0f;
            }
        }
        PlacementData placeData;
        m_PlacementObject.Place(m_OldSnapPosTile, placeData);
    }
}

void InteractorModule::HutPlaceManipulator::OnCreate()
{
    ObjectManipulator::OnCreate();
    m_szControllerFilterDebugName = "Interactor-HutPlacemode";
}

void InteractorModule::HutPlaceManipulator::OnStart(const InteractorModule::Interactor::InteractorParams* pParams)
{
    ObjectManipulator::OnStart(pParams);
    m_bMoveEnabled = true;
    if (!BlueprintInteractor::m_blueprintMode)
    {
        RayManipulator::Update(0.1f);
        ESimsCam* pSimsCam = _gd.GetPlayerCamera();
        if (pSimsCam)
        {
            m_pos = pSimsCam->GetTarget();
        }
        ClampPosToWorld(m_pos);
    }
    SetBaseCursorState(CURTarget::kCursorState_Place);
    StartPlacement((const HutPlaceManipulatorParams*)pParams);
}

void InteractorModule::HutPlaceManipulator::OnCommandPressed(
    InteractorModule::InteractorInputManager::InteractorCommand cmd,
    float)
{
    switch (cmd)
    {
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_1:
            if (m_PlacementObject.ObjectIsInHand())
            {
                TryPlacingCurrentObject();
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_3:
            BlueprintInteractor::m_blueprintMode = !BlueprintInteractor::m_blueprintMode;
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_UP:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_StickInputValueRead[0].y = 20.0f;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_DOWN:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_StickInputValueRead[0].y = -20.0f;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_LEFT:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_StickInputValueRead[0].x = -20.0f;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_RIGHT:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_StickInputValueRead[0].x = 20.0f;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CANCEL:
            if (m_PlacementObject.ObjectIsInHand())
            {
                CancelSession();
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_ROTATE_CW:
            m_bMoveEnabled = true;
            UISimulatorSupport::play_sound(kSample_ui_rotate_object);
            m_PlacementObject.Rotate(InteractorModule::PlacementObject::CCW);
            m_OldSnapPosTile.Set(0, 0);
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_ROTATE_CCW:
            m_bMoveEnabled = true;
            UISimulatorSupport::play_sound(kSample_ui_rotate_object);
            m_PlacementObject.Rotate(InteractorModule::PlacementObject::CW);
            m_OldSnapPosTile.Set(0, 0);
            break;
        case InteractorModule::InteractorInputManager::EICMD_SHOW_CATALOG:
        {
            CallbackData cbd;
            NotifyClient(CNS_SHOW_CATALOG, cbd, m_params);
            break;
        }
        case InteractorModule::InteractorInputManager::EICMD_EXIT_TOOL:
        {
            if (m_PlacementObject.GetObjectInHand())
            {
                UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
            }
            else
            {
                m_UndoRedoCommand.Erase();
                CallbackData cbd;
                NotifyClient(CNS_EXIT_TOOL, cbd, m_params);
            }
            break;
        }
    }
}

void InteractorModule::HutPlaceManipulator::OnCommandRepeated(
    InteractorModule::InteractorInputManager::InteractorCommand cmd,
    float)
{
    switch (cmd)
    {
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_UP:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_StickInputValueRead[0].y = 20.0f;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_DOWN:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_StickInputValueRead[0].y = -20.0f;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_LEFT:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_StickInputValueRead[0].x = -20.0f;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_RIGHT:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_StickInputValueRead[0].x = 20.0f;
            }
            break;
    }
}

void InteractorModule::HutPlaceManipulator::StartPlacement(
    const InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams* pParams)
{
    if (pParams)
    {
        m_params = *pParams;
        if (m_PlacementObject.CreateNewPlacementObjectFromGuid(m_params.m_ObjectGUID, m_params.m_ColorIndex))
        {
            if (m_params.m_bSetDirection)
            {
                cXObject* pObject = m_PlacementObject.GetObjectInHand();
                if (pObject)
                {
                    for (size_t index = 0; index < 4; index++)
                    {
                        if (m_params.m_Direction == pObject->GetData(cXObject::kObjDataDirection))
                        {
                            break;
                        }
                        m_PlacementObject.Rotate(InteractorModule::PlacementObject::CW);
                    }
                }
            }
            SetIsCursorModelEnabled(false);
        }
        m_params.m_pHutio = new HUTIO();
        m_params.m_pHutRecipe = new HutRecipe();
        m_params.m_pHutio->ReadHutRecipe(m_params.m_pHutRecipe, m_params.m_binaryGUID);
        m_params.m_pHutio->MakeHutPlacementObject(m_params.m_pHutRecipe);
    }
}

void InteractorModule::HutPlaceManipulator::TryPlacingCurrentObject()
{
    cXObject* pSavedObject = m_PlacementObject.GetObjectInHand();
    E_ASSERT(pSavedObject->IsInWorld());
    if (pSavedObject)
    {
        EVec2 screenpt = CalculateArrowPos(pSavedObject->GetISimInstance()->GetObCenter());
        pSavedObject->Pickup();
        CTilePt cTilePt(m_params.m_cTilePtLastPlace);
        signed short dir = pSavedObject->GetData(cXObject::kObjDataDirection);
        if (m_params.m_pHutio->IsHutPlacementObjectInBounds(m_params.m_pHutRecipe, cTilePt, dir))
        {
            if (m_params.m_pHutio->PlaceHutPlacementObject(m_params.m_pHutRecipe, cTilePt, dir))
            {
                m_params.m_pHutio->DeleteHutPlacementObject();
                m_params.m_pHutio->PlaceHut(m_params.m_pHutRecipe, cTilePt, dir);
                SAFE_DELETE(m_params.m_pHutRecipe);
                CallbackData cbd;
                cbd.m_ObjSelectorGUID = m_params.m_ObjectGUID;
                cbd.m_PlacedObject = pSavedObject;
                NotifyClient(CNS_OPERATION_STATE_SUCCESS, cbd, m_params);
                SetIsCursorModelEnabled(true);
                SetNewArrowPosition(screenpt);
                CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "HutPlaceManipulator::TryPlacingCurrentObject");
                m_PlacementObject.Destroy();
                if (BlueprintInteractor::m_blueprintMode)
                {
                    ExitBlueprintMode();
                }
            }
        }
    }
}

void InteractorModule::HutPlaceManipulator::CancelSession()
{
    CallbackData cbd;
    NotifyClient(CNS_SESSION_CANCEL, cbd, m_params);
    bool bRecomputeLightingGrid = false;
    cXObject* pObject = m_PlacementObject.GetObjectInHand();
    if (pObject)
    {
        bRecomputeLightingGrid = false;
        if (pObject->GetObjectLightSource() == kOLS_Lamp || pObject->IsWindow())
        {
            bRecomputeLightingGrid = true;
        }
        EVec2 screenpt(0.0f);
        if (pObject->GetISimInstance())
        {
            screenpt = CalculateArrowPos(pObject->GetISimInstance()->GetObCenter());
        }
        SetNewArrowPosition(screenpt);
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "HutPlaceManipulator::CancelSession");
    }
    m_PlacementObject.Destroy();
    if (m_params.m_pHutio)
    {
        m_params.m_pHutio->DeleteHutPlacementObject();
    }
    SAFE_DELETE(m_params.m_pHutRecipe);
    if (bRecomputeLightingGrid)
    {
        RecomputeLightingGrid(NULL);
    }
    SetIsCursorModelEnabled(true);
    if (BlueprintInteractor::m_blueprintMode)
    {
        ExitBlueprintMode();
    }
}
