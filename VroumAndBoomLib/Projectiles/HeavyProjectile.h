#pragma once
#include "Projectile.h"

class HeavyProjectile : public Projectile
{
public:
    void ConfigurePhysics() override;
};