#include "TrajectoryPredictor.h"

TrajectoryPredictor::TrajectoryPredictor(const cyclone::CollisionPlane& ground,
                                         cyclone::real timeStep,
                                         unsigned maxSteps)
    : ground(ground), timeStep(timeStep), maxSteps(maxSteps)
{
}

Projectile& TrajectoryPredictor::SelectGhost(ProjectileKind kind)
{
    switch (kind)
    {
    case ProjectileKind::HEAVY:
        return heavyGhost;
    case ProjectileKind::STANDARD:
    default:
        return standardGhost;
    }
}

std::vector<Vector3> TrajectoryPredictor::PredictUntilContact(const ShotSettings& settings)
{
    Projectile& ghost = SelectGhost(settings.projectileKind);
    ghost.Fire(settings);

    std::vector<Vector3> points;
    points.reserve(static_cast<size_t>(maxSteps) + 1);
    points.push_back(ghost.GetPosition());

    cyclone::Contact contact;
    cyclone::CollisionData data;
    data.contactArray = &contact;
    data.friction = 0.0;
    data.restitution = 0.0;
    data.tolerance = 0.1;

    for (unsigned step = 0; step < maxSteps; ++step)
    {
        ghost.Integrate(timeStep);
        points.push_back(ghost.GetPosition());

        data.reset(1);
        if (cyclone::CollisionDetector::sphereAndHalfSpace(ghost.GetSphere(), ground, &data) > 0)
        {
            break;
        }
    }

    return points;
}