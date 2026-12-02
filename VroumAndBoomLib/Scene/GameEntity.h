#pragma once
#include <../Cyclone_Library/body.h>

#include "EntityId.h"

class PhysicsWorld;

class GameEntity
{
public:
    virtual ~GameEntity() = default;

    virtual void ConfigurePhysics() = 0;
    virtual void RegisterPhysics(PhysicsWorld& world) = 0;
    virtual void Draw() = 0;
    
    EntityId GetId() const { return id; }
    void SetId(EntityId newId) { id = newId; }

protected:
    EntityId id{};
    cyclone::RigidBody body;
};