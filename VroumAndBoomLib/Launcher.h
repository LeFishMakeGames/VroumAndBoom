#pragma once

#include "raylib.h"

class Launcher
{
public:
    void Update(float dt);
    void Render();

    Vector3 GetAimDirection() const;

    Vector3 position{ 0.0f, 0.0f, 0.0f };
    float length = 5.0f;
    float radiusStart = 1.5f;
    float radiusEnd = 1.0f;

    float yaw = 0.0f;
    float pitch = 0.0f;
    float speed = 0.0f;
    bool fire = false;
};