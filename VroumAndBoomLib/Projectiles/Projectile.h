#pragma once
#include <raylib.h>
#include <../Cyclone_Library/collide_fine.h>

#include "Scene/GameEntity.h"
#include "ShotSettings.h"

class Projectile : public GameEntity
{
public:
    ~Projectile() override = default;

    void Fire(const ShotSettings& settings);

    void RegisterPhysics(PhysicsWorld& world) override;
    void Draw() override;

    void Integrate(cyclone::real dt);
    void AdvanceAge(cyclone::real dt);

    void RefreshTransforms();

    Vector3 GetPosition() const;
    const cyclone::CollisionSphere& GetSphere() const { return sphere; }
    bool IsExpired() const;

protected:
    void ApplyParameters(float mass, float radius,
                         float linearDamping, float angularDamping,
                         Color drawColor);

    cyclone::CollisionSphere sphere;
    Color color = WHITE;
    cyclone::real age = 0.0;
};