#pragma once
#include <raylib.h>

#include "ShotSettings.h"

class Launcher
{
public:

    void Update(float dt);
    
    void Render() const;

    ShotSettings GetShotSettings() const;

    ProjectileKind GetKind() const { return kind; }
    float GetSpeed() const { return speed; }
    const Vector3& GetPosition() const { return position; }

private:
    Vector3 position = { -8.0f, 1.0f, 0.0f };
    float yaw = 0.0f;  
    float pitch = 0.0f; 
    float speed = 15.0f;
    ProjectileKind kind = ProjectileKind::STANDARD;
};