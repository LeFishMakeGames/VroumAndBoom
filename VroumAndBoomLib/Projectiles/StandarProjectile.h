#pragma once
#include "Projectile.h"

class StandardProjectile : public Projectile
{
public:
    void ConfigurePhysics() override;
};