#include "target/game/cameramanager.h"
#include "target/game/camera.h"
#include "target/game/global.h"

CameraManager* CameraManager::s_pCameraManager = NULL;

CameraManager::CameraManager() { m_pCamera = NULL; }

CameraManager::~CameraManager() {}

void CameraManager::Initialize() const {}

void CameraManager::Update() const
{
    CameraDirector* pCurCamDir = _globals._pCurCameraDirector;
    if (m_pCamera)
    {
        _globals.SetCameraDirector(_globals.m_pCameraDirector);
        m_pCamera->Update();
        _globals.m_vCameraRotDegrees = m_pCamera->GetRotAng();
    }
    _globals.SetCameraDirector(pCurCamDir);
}

CameraManager* CameraManager::GetSingleton()
{
    if (!s_pCameraManager)
    {
        s_pCameraManager = new CameraManager();
        s_pCameraManager->Initialize();
    }
    return s_pCameraManager;
}

void CameraManager::SetCamera(ESimsCam* camera) { m_pCamera = camera; }

ESimsCam* CameraManager::GetCamera() const { return m_pCamera; }
