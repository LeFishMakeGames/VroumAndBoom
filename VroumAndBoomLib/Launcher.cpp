#include "Launcher.h"

#include "InputController.h"
#include "raymath.h"
#include <cmath>

void Launcher::Update(float dt)
{
    const InputSnapshot& input = Input::Get();

    yaw   = input.yaw;
    pitch = input.pitch;
    speed = input.speed;
    fire  = input.fire;
}

Vector3 Launcher::GetAimDirection() const
{
    float yawRad   = yaw * DEG2RAD;
    float pitchRad = pitch * DEG2RAD;

    Vector3 dir{
        std::cos(pitchRad) * std::sin(yawRad),
        std::sin(pitchRad),
        std::cos(pitchRad) * std::cos(yawRad)
    };

    return Vector3Normalize(dir);
}

void Launcher::Render()
{
    Vector3 dir = GetAimDirection();
    Vector3 startPos = position;
    Vector3 endPos = Vector3Add(startPos, Vector3Scale(dir, length));

    DrawCylinderEx(startPos, endPos, radiusStart, radiusEnd, 40, GRAY);
    DrawCylinderWiresEx(startPos, endPos, radiusStart, radiusEnd, 40, BLACK);
}