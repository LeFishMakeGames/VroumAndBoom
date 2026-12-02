#pragma once
#include <vector>
#include <raylib.h>
#include <../Cyclone_Library/collide_fine.h>

#include "HeavyProjectile.h"
#include "ShotSettings.h"
#include "StandarProjectile.h"

class TrajectoryPredictor
{
public:
    explicit TrajectoryPredictor(const cyclone::CollisionPlane& ground,
                                 cyclone::real timeStep = 1.0 / 60.0,
                                 unsigned maxSteps = 600);

    std::vector<Vector3> PredictUntilContact(const ShotSettings& settings);

private:
    Projectile& SelectGhost(ProjectileKind kind);

    cyclone::CollisionPlane ground;
    cyclone::real timeStep;
    unsigned maxSteps;

    StandardProjectile standardGhost;
    HeavyProjectile heavyGhost;
};