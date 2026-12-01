// PhysicsWorld.h
#pragma once
#include <vector>
#include <../Cyclone_Library/cyclone.h>

struct EntityId { uint32_t slot; uint32_t generation; };

enum class ShapeKind { Sphere, Box, Plane };

struct PhysicsRegistration 
{
    EntityId id;
    cyclone::RigidBody* bodyPtr;
    cyclone::CollisionPrimitive* colliderPtr;

    ShapeKind kind;
};

class PhysicsWorld 
{
private : 
    bool hasRoom() const { return data_.contactsLeft > 0; }
    cyclone::Vector3<PhysicsRegistration> regs_;
    cyclone::Vector3<cyclone::CollisionPlane*> planes_;
    cyclone::Vector3<cyclone::Contact> contacts_;
    cyclone::CollisionSphere* spherePtr;
    cyclone::CollisionBox* boxPtr;
    cyclone::CollisionData data_;
    cyclone::ContactResolver resolver_;
    bool lastStepComplete_ = true;
public : 
    PhysicsWorld(unsigned maxContacts = 256);
    void registerSphere(EntityId id, cyclone::RigidBody& b, cyclone::CollisionSphere& s);
    void registerBox(EntityId id, cyclone::RigidBody& b, cyclone::CollisionBox& box);
    void registerPlane(cyclone::CollisionPlane& plane);
    void unregisterObject(EntityId id);
    void step(cyclone::real dt);
    void reset();
    size_t registrationCount() const { return regs_.size(); }



};