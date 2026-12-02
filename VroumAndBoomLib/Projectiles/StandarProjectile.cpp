#include "StandarProjectile.h"

#include "raylib.h"


void StandardProjectile::ConfigurePhysics()
{
    ApplyParameters(2.0f,
                    0.3f,
                    0.99f,
                    0.8f,
                    RED);
}