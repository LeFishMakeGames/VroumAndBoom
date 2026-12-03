#pragma once
#include <raylib.h>

enum class ProjectileKind
{
    STANDARD,
    HEAVY
};

struct ShotSettings
{
    Vector3 origin = { -8.0f, 1.0f, 0.0f };
    Vector3 direction = { 1.0f, 0.0f, 0.0f };
    float speed = 0.0f;
    ProjectileKind projectileKind = ProjectileKind::STANDARD;
};