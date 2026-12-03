#pragma once
#include <cstdint>
#include <vector>
#include "collide_fine.h"
#include "collision/PhysicTypes.h"
#include "collision/CollisionEvent.h"
#include "collision/Observer.h"

enum class ShapeKind { Sphere, Box };

struct PhysicsRegistration 
{
    EntityId id;
    cyclone::RigidBody* bodyPtr = nullptr;
    cyclone::CollisionPrimitive* colliderPtr = nullptr;
    ShapeKind kind = ShapeKind::Sphere;
};

class PhysicsWorld 
{
public:
    explicit PhysicsWorld(unsigned maxContacts = 256, unsigned velocityIterations = 100,
                          unsigned positionIterations = 100);
    PhysicsWorld(const PhysicsWorld&) = delete;
    PhysicsWorld& operator=(const PhysicsWorld&) = delete;
    
    bool registerSphere(EntityId id, cyclone::RigidBody& body, cyclone::CollisionSphere& sphere);
    bool registerBox(EntityId id, cyclone::RigidBody& body, cyclone::CollisionBox& box);
    void registerPlane(cyclone::CollisionPlane& plane);
    void unregisterObject(EntityId id);
    
    void step(cyclone::real dt);
    unsigned detectContacts();
    void reset();
    
    void resetEventHistory()
    {
        generator_.reset();
    }
    void setMaterial(cyclone::real friction, cyclone::real restitution, cyclone::real tolerance = (cyclone::real)0.1);

    CollisionEventDispatcher::Token subscribe(ICollisionListener* l)
    {
        return dispatcher_.subscribe(l);
    }
    
    void unsubscribe(CollisionEventDispatcher::Token t)
    {
        dispatcher_.unsubscribe(t);
    }

    std::size_t registrationCount() const
    {
        return regs_.size();
    }
    
    bool isRegistered(EntityId id) const;
    
    unsigned lastContactCount() const
    {
        return data_.contactCount;
    }
    
    int contactsLeft() const
    {
        return data_.contactsLeft;
    }
    
    bool lastStepComplete() const
    {
        return lastCoverage_ == Coverage::Complete;
    }
    
    unsigned contactsInvolving(const cyclone::RigidBody* body) const;
    
    std::uint64_t integrationCount() const
    {
        return integrations_;
    }
   
    std::size_t activePairCount() const
    {
        return generator_.activePairCount();
    }

private:
    
    Coverage buildContacts();
    
    static bool isFixed(const PhysicsRegistration& r)
    {
        return r.bodyPtr->getInverseMass() <= 0;
    }
    
    static unsigned detectPair(const PhysicsRegistration& a, const PhysicsRegistration& b, cyclone::CollisionData* d);
    
    bool add(EntityId id, cyclone::RigidBody& body, cyclone::CollisionPrimitive& col, ShapeKind kind);

    std::vector<PhysicsRegistration> regs_;
    std::vector<cyclone::CollisionPlane*> planes_;
    std::vector<cyclone::Contact> contacts_;
    cyclone::CollisionData data_;
    cyclone::ContactResolver resolver_;

    SnapshotObserver observer_;
    CollisionEventGenerator generator_;
    CollisionEventDispatcher dispatcher_;
    std::uint64_t stepIndex_ = 0;
    std::uint64_t integrations_ = 0;
    bool dispatching_ = false;
    std::vector<EntityId> pendingUnregister_;
    Coverage lastCoverage_ = Coverage::Complete;
};