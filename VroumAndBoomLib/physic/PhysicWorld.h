#pragma once
#include <cstdint>
#include <vector>
#include "collide_fine.h"
#include "collision/PhysicTypes.h"
#include "collision/CollisionEvent.h"
#include "collision/Observer.h"

enum class ShapeKind { SPHERE, BOX };

struct PhysicsRegistration
{
    EntityId id;
    cyclone::RigidBody* bodyPtr = nullptr;
    cyclone::CollisionPrimitive* colliderPtr = nullptr;
    ShapeKind kind = ShapeKind::SPHERE;
};

class PhysicsWorld
{
public:
    explicit PhysicsWorld(unsigned maxContacts = 256, unsigned velocityIterations = 100,
                          unsigned positionIterations = 100);
    PhysicsWorld(const PhysicsWorld&) = delete;
    PhysicsWorld& operator=(const PhysicsWorld&) = delete;

    bool RegisterSphere(EntityId id, cyclone::RigidBody& body, cyclone::CollisionSphere& sphere);
    bool RegisterBox(EntityId id, cyclone::RigidBody& body, cyclone::CollisionBox& box);
    void RegisterPlane(cyclone::CollisionPlane& plane);
    void UnregisterObject(EntityId id);

    void Step(cyclone::real dt);
    unsigned DetectContacts();
    void Reset();

    void ResetEventHistory()
    {
        generator.Reset();
    }
    void SetMaterial(cyclone::real friction, cyclone::real restitution, cyclone::real tolerance = (cyclone::real)0.1);

    CollisionEventDispatcher::Token Subscribe(ICollisionListener* l)
    {
        return dispatcher.Subscribe(l);
    }

    void Unsubscribe(CollisionEventDispatcher::Token t)
    {
        dispatcher.Unsubscribe(t);
    }

    std::size_t RegistrationCount() const
    {
        return regs.size();
    }

    bool IsRegistered(EntityId id) const;

    unsigned LastContactCount() const
    {
        return data.contactCount;
    }

    int ContactsLeft() const
    {
        return data.contactsLeft;
    }

    bool LastStepComplete() const
    {
        return lastCoverage == Coverage::COMPLETE;
    }

    unsigned ContactsInvolving(const cyclone::RigidBody* body) const;

    std::uint64_t IntegrationCount() const
    {
        return integrations;
    }

    std::size_t ActivePairCount() const
    {
        return generator.ActivePairCount();
    }

private:
    Coverage BuildContacts();

    static bool IsFixed(const PhysicsRegistration& r)
    {
        return r.bodyPtr->getInverseMass() <= 0;
    }

    static unsigned DetectPair(const PhysicsRegistration& a, const PhysicsRegistration& b, cyclone::CollisionData* d);

    bool Add(EntityId id, cyclone::RigidBody& body, cyclone::CollisionPrimitive& col, ShapeKind kind);

    std::vector<PhysicsRegistration> regs;
    std::vector<cyclone::CollisionPlane*> planes;
    std::vector<cyclone::Contact> contacts;
    cyclone::CollisionData data;
    cyclone::ContactResolver resolver;

    SnapshotObserver observer;
    CollisionEventGenerator generator;
    CollisionEventDispatcher dispatcher;
    std::uint64_t stepIndex = 0;
    std::uint64_t integrations = 0;
    bool dispatching = false;
    std::vector<EntityId> pendingUnregister;
    Coverage lastCoverage = Coverage::COMPLETE;
};
