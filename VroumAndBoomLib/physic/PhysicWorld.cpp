#include "PhysicWorld.h"

using namespace cyclone;

PhysicsWorld::PhysicsWorld(unsigned maxContacts, unsigned velIter, unsigned posIter)
    : contacts(maxContacts), resolver(1u)
{
    resolver.setIterations(velIter, posIter);
    resolver.setObserver(&observer);
    data.contactArray = contacts.data();
    data.friction = (real)0.5;
    data.restitution = (real)0;
    data.tolerance = (real)0.1;
    data.reset(maxContacts);
}

bool PhysicsWorld::Add(EntityId id, RigidBody& body, CollisionPrimitive& col, ShapeKind kind)
{
    for (const PhysicsRegistration& r : regs)
        if (r.id == id || r.bodyPtr == &body) return false;
    PhysicsRegistration r;
    r.id = id;
    r.bodyPtr = &body;
    r.colliderPtr = &col;
    r.kind = kind;
    regs.push_back(r);
    observer.Bind(&body, id);
    return true;
}

bool PhysicsWorld::RegisterSphere(EntityId id, RigidBody& body, CollisionSphere& s)
{
    return Add(id, body, s, ShapeKind::SPHERE);
}

bool PhysicsWorld::RegisterBox(EntityId id, RigidBody& body, CollisionBox& b)
{
    return Add(id, body, b, ShapeKind::BOX);
}

void PhysicsWorld::RegisterPlane(CollisionPlane& plane)
{
    planes.push_back(&plane);
}

bool PhysicsWorld::IsRegistered(EntityId id) const
{
    for (const PhysicsRegistration& r : regs) if (r.id == id) return true;
    return false;
}

void PhysicsWorld::UnregisterObject(EntityId id)
{
    if (dispatching) { pendingUnregister.push_back(id); return; }
    for (std::size_t i = 0; i < regs.size(); ++i)
    {
        if (regs[i].id == id)
        {
            observer.Unbind(regs[i].bodyPtr);
            regs.erase(regs.begin() + i);
            break;
        }
    }
    generator.PurgeEntity(id);
}

void PhysicsWorld::Reset()
{
    generator.Reset();
    stepIndex = 0;
    integrations = 0;
    observer.BeginStep();
    data.reset((unsigned)contacts.size());
}

void PhysicsWorld::SetMaterial(real friction, real restitution, real tolerance)
{
    data.friction = friction;
    data.restitution = restitution;
    data.tolerance = tolerance;
}

unsigned PhysicsWorld::ContactsInvolving(const RigidBody* body) const
{
    unsigned n = 0;
    for (unsigned i = 0; i < data.contactCount; ++i)
        if (contacts[i].body[0] == body || contacts[i].body[1] == body) ++n;
    return n;
}

unsigned PhysicsWorld::DetectPair(const PhysicsRegistration& a, const PhysicsRegistration& b, CollisionData* d)
{
    if (a.kind == ShapeKind::SPHERE && b.kind == ShapeKind::SPHERE)
        return CollisionDetector::sphereAndSphere(*static_cast<CollisionSphere*>(a.colliderPtr), *static_cast<CollisionSphere*>(b.colliderPtr), d);

    if (a.kind == ShapeKind::BOX && b.kind == ShapeKind::BOX)
        return CollisionDetector::boxAndBox(*static_cast<CollisionBox*>(a.colliderPtr), *static_cast<CollisionBox*>(b.colliderPtr), d);

    const PhysicsRegistration& box    = (a.kind == ShapeKind::BOX) ? a : b;
    const PhysicsRegistration& sphere = (a.kind == ShapeKind::BOX) ? b : a;
    return CollisionDetector::boxAndSphere(*static_cast<CollisionBox*>(box.colliderPtr), *static_cast<CollisionSphere*>(sphere.colliderPtr), d);
}

Coverage PhysicsWorld::BuildContacts()
{
    for (PhysicsRegistration& r : regs) r.colliderPtr->calculateInternals();

    data.reset((unsigned)contacts.size());
    Coverage coverage = Coverage::COMPLETE;

    for (std::size_t i = 0; i < regs.size(); ++i)
    {
        const bool fixedI = IsFixed(regs[i]);

        for (std::size_t j = i + 1; j < regs.size(); ++j)
        {
            if (fixedI && IsFixed(regs[j])) continue;
            if (!data.hasMoreContacts()) { coverage = Coverage::INCOMPLETE; continue; }
            DetectPair(regs[i], regs[j], &data);
        }

        if (fixedI) continue;
        for (CollisionPlane* p : planes)
        {
            if (!data.hasMoreContacts())
            {
                coverage = Coverage::INCOMPLETE;
                continue;
            }
            if (regs[i].kind == ShapeKind::SPHERE)
                CollisionDetector::sphereAndHalfSpace(*static_cast<CollisionSphere*>(regs[i].colliderPtr), *p, &data);
            else
                CollisionDetector::boxAndHalfSpace(*static_cast<CollisionBox*>(regs[i].colliderPtr), *p, &data);
        }
    }
    return coverage;
}

unsigned PhysicsWorld::DetectContacts()
{
    lastCoverage = BuildContacts();
    return data.contactCount;
}

void PhysicsWorld::Step(real dt)
{
    for (PhysicsRegistration& r : regs)
        if (!IsFixed(r))
        {
            r.bodyPtr->integrate(dt);
            ++integrations;
        }

    lastCoverage = BuildContacts();

    observer.BeginStep();
    resolver.resolveContacts(data.contactArray, data.contactCount, dt);

    for (PhysicsRegistration& r : regs)
    {
        r.bodyPtr->calculateDerivedData();
        r.colliderPtr->calculateInternals();
    }

    std::vector<CollisionEvent> events;
    generator.Generate(observer.Snapshots(), lastCoverage, stepIndex++, events);

    dispatching = true;
    dispatcher.Publish(events);
    dispatching = false;
    std::vector<EntityId> pending;
    pending.swap(pendingUnregister);
    for (EntityId id : pending) UnregisterObject(id);
}
