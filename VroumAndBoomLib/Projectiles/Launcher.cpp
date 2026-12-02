#include "Launcher.h"

#include <cmath>

#include "Input/InputController.h"

void Launcher::Update(float dt)
{
    (void)dt;

    const InputSnapshot& input = Input::Get();

    yaw = input.yaw;
    pitch = input.pitch;
    speed = input.speed;

    if (input.projectileSlot == 1) kind = ProjectileKind::Standard;
    if (input.projectileSlot == 2) kind = ProjectileKind::Heavy;
}

ShotSettings Launcher::GetShotSettings() const
{
    const float yawRad = yaw * DEG2RAD;
    const float pitchRad = pitch * DEG2RAD;
    
    ShotSettings settings;
    settings.origin = position;
    settings.direction = {
        std::cos(pitchRad) * std::cos(yawRad),
        std::sin(pitchRad),
        std::cos(pitchRad) * std::sin(yawRad)
    };
    settings.speed = speed;
    settings.projectileKind = kind;
    return settings;
}

void Launcher::Render() const
{
    const ShotSettings settings = GetShotSettings();
    const Vector3 barrelEnd = {
        position.x + settings.direction.x * 1.5f,
        position.y + settings.direction.y * 1.5f,
        position.z + settings.direction.z * 1.5f
    };

    DrawCube(position, 0.8f, 0.8f, 0.8f, DARKBLUE);
    DrawCubeWires(position, 0.8f, 0.8f, 0.8f, BLACK);
    DrawCylinderEx(position, barrelEnd, 0.2f, 0.15f, 12, BLUE);
}