#pragma once

class CameraManager;
class ESimsCam;

class CameraManager
{
public:
    CameraManager();
    ~CameraManager();
    void Initialize() const;
    void Update() const;
    static CameraManager* GetSingleton();
    void SetCamera(ESimsCam* camera);
    ESimsCam* GetCamera() const;

private:
    ESimsCam* m_pCamera;

    static CameraManager* s_pCameraManager;
};
