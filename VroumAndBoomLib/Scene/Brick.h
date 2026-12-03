#pragma once
#include <raylib.h>
#include <../Cyclone_Library/collide_fine.h>

#include "Scene/GameEntity.h"

class Brick : public GameEntity
{
public:
    Brick() = default;
    ~Brick() override = default;

    void Init(EntityId entityId,
              const Vector3& position,
              const Vector3& halfExtents,
              float mass,
              Color drawColor);

    void ConfigurePhysics() override;
    void RegisterPhysics(PhysicsWorld& world) override;
    void Draw() override;

    Vector3 GetPosition() const;
    const cyclone::CollisionBox& GetBox() const { return box; }

private:
    cyclone::CollisionBox box;
    Vector3 halfSize{ 0.5f, 0.5f, 0.5f };
    float brickMass = 2.0f;
    Color color = ORANGE;
};
