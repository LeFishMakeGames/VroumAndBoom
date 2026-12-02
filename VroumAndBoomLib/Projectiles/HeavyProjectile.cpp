#include "HeavyProjectile.h"

void HeavyProjectile::ConfigurePhysics()
{
    ApplyParameters(8.0f,
                    0.5f,
                    0.995f,
                    0.8f,
                    DARKGRAY);
}