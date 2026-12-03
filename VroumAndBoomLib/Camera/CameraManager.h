#pragma once
#include "raylib.h"
#include "raymath.h"
#include "rcamera.h"
#include "Input/InputController.h"

class CameraManager
{
public:
    void Init();
    void Update(float dt);
    void Render();
    
    void Begin() const { BeginMode3D(camera); }
    void End() const { EndMode3D(); }

   
    Camera3D& GetCamera() {return camera;}
    void SetTarget(const Vector3& newTarget) { target = newTarget; }
    
    
private:
    Camera3D camera;
    Vector3 target{ 0.0f, 0.0f, 0.0f };
    float yaw = 0.0f;
    float pitch = 0.5f;
    float distance = 10.0f;

    enum CameraMode
    {
        ORBITAL,
        FREECAM
    };
    CameraMode cameraMode = CameraMode::ORBITAL;
    
    const char* CameraModeToString(CameraMode mode)
    {
        switch (mode)
        {
        case ORBITAL: return "Orbital";
        case FREECAM: return "Freecam";
        }
        return "";
    }
};
