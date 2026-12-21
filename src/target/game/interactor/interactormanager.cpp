#include "target/game/interactor/interactormanager.h"
#include "target/game/interactor/interactortypes.h"
#include "directinteractor.h"
#include "siminteractor.h"
#include "objectmanipulator.h"
#include "wallpainter.h"
#include "wallmanipulator.h"
#include "floorpainter.h"
#include "socialmodeinteractor.h"
#include "rayinteractor.h"
#include "target/game/ui/targets/hutio.h"
#include "hutplacemanipulator.h"
#include "interactorinputmanager.h"
#include "interactorvisualizer.h"
#include "target/game/cameramanager.h"
#include "target/game/camera.h"
#include "target/game/global.h"
#include "target/game/eorhouse.h"
#include "common/base/e_standard_macros.h"


InteractorModule::InteractorManager* InteractorModule::InteractorManager::s_pInteractorManager;
InteractorModule::InteractorInputManager* InteractorModule::InteractorManager::s_pInputManager;
InteractorModule::InteractorVisualizer* InteractorModule::InteractorManager::s_pVisualizer;

InteractorModule::InteractorManager::InteractorManager() : m_bIsInitialized(false), m_ChangePlayerInteractorFlags(0) {}

void InteractorModule::InteractorManager::Initialize(InteractorModule::InteractorManager::InteractorParams& params)
{
    m_Params = params;
    if (m_Params.m_ActivePlayerCount < 0 || m_Params.m_MaxPlayerCount < 0 ||
        m_Params.m_ActivePlayerCount > m_Params.m_MaxPlayerCount)
    {
        return;
    }
    SAFE_DELETE(s_pInputManager);
    s_pInputManager = new InteractorInputManager(m_Params.m_ActivePlayerCount);
    SAFE_DELETE(s_pVisualizer);
    s_pVisualizer = new InteractorVisualizer();
    s_pVisualizer->Initialize();
    if (m_bIsInitialized)
    {
        DestroyPlayerInteractorSets();
    }
    CreatePlayerInteractorSets();
    m_ActiveInteractorSet.clear();
    m_ActiveInteractorSet.reserve(m_Params.m_ActivePlayerCount);
    m_ActiveInteractorSet.resize(m_Params.m_ActivePlayerCount);
    m_ChangePlayerInteractorFlags = 0;
    m_ChangeInteractorTypeSet.clear();
    m_ChangeInteractorTypeSet.reserve(m_Params.m_ActivePlayerCount);
    m_ChangeInteractorTypeSet.insert(
        m_ChangeInteractorTypeSet.begin(), m_Params.m_ActivePlayerCount,
        eastl::make_pair(InteractorModule::INVALID_TYPE, (const InteractorModule::Interactor::InteractorParams*)NULL));
    m_InteractorInfo.clear();
    m_InteractorInfo.reserve(m_Params.m_ActivePlayerCount);
    m_InteractorInfo.resize(m_Params.m_ActivePlayerCount);
    m_bIsInitialized = true;
}

void InteractorModule::InteractorManager::Shutdown()
{
    if (m_bIsInitialized)
    {
        DestroyPlayerInteractorSets();
        s_pVisualizer->Shutdown();
        SAFE_DELETE(s_pVisualizer);
        SAFE_DELETE(s_pInputManager);
        m_bIsInitialized = false;
    }
}

void InteractorModule::InteractorManager::Update(float delta)
{
    if (m_bIsInitialized)
    {
        s_pInputManager->Update(delta);
        UpdateActivePlayerInteractors(delta);
    }
}

bool InteractorModule::InteractorManager::ChangeActiveInteractorToNull(int playerId)
{
    if (!IsValidPlayerId(playerId))
    {
        return false;
    }
    unsigned char playerBitToCheck = 1 << playerId;
    if (m_ChangePlayerInteractorFlags & playerBitToCheck)
    {
        return false;
    }
    m_ChangePlayerInteractorFlags |= playerBitToCheck;
    m_ChangeInteractorTypeSet[playerId] =
        eastl::make_pair(InteractorModule::INVALID_TYPE, (const InteractorModule::Interactor::InteractorParams*)NULL);
    return true;
}

InteractorModule::InteractorType InteractorModule::InteractorManager::GetPlayerInteractorType(int playerId)
{
    if (!IsValidPlayerId(playerId))
    {
        return InteractorModule::INVALID_TYPE;
    }
    const ActiveInteractor& activeInteractor = m_ActiveInteractorSet[playerId];
    return activeInteractor.m_Type;
}

InteractorModule::Interactor* InteractorModule::InteractorManager::GetPlayerInteractor(
    int playerId,
    InteractorModule::InteractorType type)
{
    if (IsValidPlayerId(playerId))
    {
        ActiveInteractor& activeInteractor = m_ActiveInteractorSet[playerId];
        if (type == INVALID_TYPE || activeInteractor.m_Type == type)
        {
            return activeInteractor.m_Interactor;
        }
    }
    return NULL;
}

const InteractorModule::InteractorInfo& InteractorModule::InteractorManager::GetPlayerInteractorInfo(int playerId) const
{
    if (!IsValidPlayerId(playerId))
    {
        playerId = 0;
    }
    return m_InteractorInfo[playerId];
}

InteractorModule::InteractorManager* InteractorModule::InteractorManager::GetSingleton()
{
    if (s_pInteractorManager == NULL)
    {
        s_pInteractorManager = new InteractorManager();
    }
    return s_pInteractorManager;
}

InteractorModule::InteractorInputManager* InteractorModule::InteractorManager::GetInputManager()
{ return InteractorModule::InteractorManager::s_pInputManager; }

InteractorModule::InteractorVisualizer* InteractorModule::InteractorManager::GetVisualizer()
{ return InteractorModule::InteractorManager::s_pVisualizer; }

bool InteractorModule::InteractorManager::IsInitialized() { return m_bIsInitialized; }

void InteractorModule::InteractorManager::CreatePlayerInteractorSets()
{
    m_PlayerInteractorSets.reserve(m_Params.m_ActivePlayerCount);
    m_PlayerInteractorSets.resize(m_Params.m_ActivePlayerCount);
    for (int i = 0; i < m_Params.m_ActivePlayerCount; i++)
    {
        eastl::vector<InteractorModule::Interactor*, eastl::allocator>& interactorSet = m_PlayerInteractorSets[i];
        interactorSet.resize(10);
        interactorSet[0] = new DirectInteractor();
        interactorSet[0]->OnCreate();
        interactorSet[2] = new SimInteractor();
        interactorSet[2]->OnCreate();
        interactorSet[1] = new RayInteractor();
        interactorSet[1]->OnCreate();
        interactorSet[3] = new GrabManipulator();
        interactorSet[3]->OnCreate();
        interactorSet[7] = new PlaceManipulator();
        interactorSet[7]->OnCreate();
        interactorSet[4] = new WallManipulator();
        interactorSet[4]->OnCreate();
        interactorSet[5] = new WallPainter();
        interactorSet[5]->OnCreate();
        interactorSet[6] = new FloorPainter();
        interactorSet[6]->OnCreate();
        interactorSet[8] = NULL;
        interactorSet[9] = new HutPlaceManipulator();
        interactorSet[9]->OnCreate();
    }
}

void InteractorModule::InteractorManager::DestroyPlayerInteractorSets()
{
    for (int i = 0; i < m_Params.m_ActivePlayerCount; i++)
    {
        InteractorModule::Interactor* pInteractor = GetPlayerInteractor(i, InteractorModule::INVALID_TYPE);
        if (pInteractor)
        {
            pInteractor->OnStop();
        }
        eastl::vector<InteractorModule::Interactor*, eastl::allocator>& interactorSet = m_PlayerInteractorSets[i];
        if (interactorSet[0])
        {
            interactorSet[0]->OnDestroy();
            SAFE_DELETE(interactorSet[0]);
        }
        if (interactorSet[2])
        {
            interactorSet[2]->OnDestroy();
            SAFE_DELETE(interactorSet[2]);
        }
        if (interactorSet[1])
        {
            interactorSet[1]->OnDestroy();
            SAFE_DELETE(interactorSet[1]);
        }
        if (interactorSet[3])
        {
            interactorSet[3]->OnDestroy();
            SAFE_DELETE(interactorSet[3]);
        }
        if (interactorSet[7])
        {
            interactorSet[7]->OnDestroy();
            SAFE_DELETE(interactorSet[7]);
        }
        if (interactorSet[4])
        {
            interactorSet[4]->OnDestroy();
            SAFE_DELETE(interactorSet[4]);
        }
        if (interactorSet[5])
        {
            interactorSet[5]->OnDestroy();
            SAFE_DELETE(interactorSet[5]);
        }
        if (interactorSet[6])
        {
            interactorSet[6]->OnDestroy();
            SAFE_DELETE(interactorSet[6]);
        }
        if (interactorSet[8])
        {
            interactorSet[8]->OnDestroy();
            SAFE_DELETE(interactorSet[8]);
        }
    }
}

bool InteractorModule::InteractorManager::IsValidPlayerId(int playerId) const
{
    if (!m_bIsInitialized)
    {
        return false;
    }
    if (playerId < 0 || playerId >= m_Params.m_ActivePlayerCount || playerId >= 8)
    {
        return false;
    }
    return true;
}

void InteractorModule::InteractorManager::UpdateActivePlayerInteractors(float delta)
{
    for (int i = 0; i < m_Params.m_ActivePlayerCount; i++)
    {
        unsigned char playerBitToCheck = 1 << i;
        ActiveInteractor& activeInteractor = m_ActiveInteractorSet[i];
        if (m_ChangePlayerInteractorFlags & playerBitToCheck)
        {
            m_ChangePlayerInteractorFlags &= ~playerBitToCheck;
            InteractorModule::InteractorType interactorType = m_ChangeInteractorTypeSet[i].first;
            if (activeInteractor.m_Type != INVALID_TYPE && activeInteractor.m_Type != interactorType)
            {
                if (activeInteractor.m_Interactor)
                {
                    activeInteractor.m_Interactor->OnStop();
                    activeInteractor.m_Interactor = NULL;
                }
            }
            if (interactorType != INVALID_TYPE && activeInteractor.m_Type != interactorType)
            {
                InteractorModule::Interactor* pInteractorToChangeTo = m_PlayerInteractorSets[i][interactorType];
                if (pInteractorToChangeTo)
                {
                    activeInteractor.m_Type = interactorType;
                    activeInteractor.m_Interactor = pInteractorToChangeTo;
                    const InteractorModule::Interactor::InteractorParams* pParams = m_ChangeInteractorTypeSet[i].second;
                    activeInteractor.m_Interactor->OnStart(pParams);
                    delete pParams;
                    m_ChangeInteractorTypeSet[i].second = NULL;
                }
            }
            else if (interactorType != INVALID_TYPE && activeInteractor.m_Type == interactorType)
            {
                SAFE_DELETE(m_ChangeInteractorTypeSet[i].second);
            }
            else if (interactorType == INVALID_TYPE)
            {
                activeInteractor.m_Type = InteractorModule::INVALID_TYPE;
                activeInteractor.m_Interactor = NULL;
            }
        }
        if (activeInteractor.m_Type != INVALID_TYPE && activeInteractor.m_Interactor)
        {
            ESimsCam* pCamera = CameraManager::GetSingleton()->GetCamera();
            activeInteractor.m_Interactor->AttachCamera(pCamera);
            activeInteractor.m_Interactor->Update(delta);
            if (_globals._pCurHouse && _globals._pCurHouse->m_pObjectMan)
            {
                EIObjectMan* pObjMan = _globals._pCurHouse->m_pObjectMan;
                activeInteractor.m_Interactor->UpdateObjectHighlights(pObjMan);
            }
            activeInteractor.m_Interactor->GetInteractorInfo(m_InteractorInfo[i]);
            if (pCamera)
            {
                pCamera->ValidateCursorPosition(&activeInteractor.m_Interactor->GetPos());
            }
            activeInteractor.m_Interactor->AttachCamera(NULL);
        }
    }
}
