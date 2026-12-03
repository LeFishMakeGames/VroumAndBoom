#include "PhysicWorld.h"

using namespace cyclone;

PhysicsWorld::PhysicsWorld(unsigned maxContacts, unsigned velIter, unsigned posIter)
    : contacts_(maxContacts), resolver_(1u)
{
    resolver_.setIterations(velIter, posIter);
    resolver_.setObserver(&observer_);
    data_.contactArray = contacts_.data();
    data_.friction = (real)0.5;
    data_.restitution = (real)0;
    data_.tolerance = (real)0.1;
    data_.reset(maxContacts);
}

bool PhysicsWorld::add(EntityId id, RigidBody& body, CollisionPrimitive& col, ShapeKind kind)
{
    for (const PhysicsRegistration& r : regs_)
        if (r.id == id || r.bodyPtr == &body) return false;
    PhysicsRegistration r;
    r.id = id; r.bodyPtr = &body; r.colliderPtr = &col; r.kind = kind;
    regs_.push_back(r);
    observer_.bind(&body, id);
    return true;
}

bool PhysicsWorld::registerSphere(EntityId id, RigidBody& body, CollisionSphere& s)
{
    return add(id, body, s, ShapeKind::Sphere);
}

bool PhysicsWorld::registerBox(EntityId id, RigidBody& body, CollisionBox& b)
{
    return add(id, body, b, ShapeKind::Box);
}

void PhysicsWorld::registerPlane(CollisionPlane& plane)
{
    planes_.push_back(&plane);
}


bool PhysicsWorld::isRegistered(EntityId id) const
{
    for (const PhysicsRegistration& r : regs_) if (r.id == id) return true;
    return false;
}


void PhysicsWorld::unregisterObject(EntityId id)
{
    if (dispatching_) { pendingUnregister_.push_back(id); return; }
    for (std::size_t i = 0; i < regs_.size(); ++i)
    {
        if (regs_[i].id == id) 
        {
            observer_.unbind(regs_[i].bodyPtr);
            regs_.erase(regs_.begin() + i);
            break;
        }
    }
    generator_.purgeEntity(id);
}

void PhysicsWorld::reset()
{
    generator_.reset();
    stepIndex_ = 0;
    integrations_ = 0;
    observer_.beginStep();
    data_.reset((unsigned)contacts_.size());
}

void PhysicsWorld::setMaterial(real friction, real restitution, real tolerance)
{
    data_.friction = friction; data_.restitution = restitution; data_.tolerance = tolerance;
}

unsigned PhysicsWorld::contactsInvolving(const RigidBody* body) const
{
    unsigned n = 0;
    for (unsigned i = 0; i < data_.contactCount; ++i)
        if (contacts_[i].body[0] == body || contacts_[i].body[1] == body) ++n;
    return n;
}

unsigned PhysicsWorld::detectPair(const PhysicsRegistration& a, const PhysicsRegistration& b, CollisionData* d)
{
    if (a.kind == ShapeKind::Sphere && b.kind == ShapeKind::Sphere)
        return CollisionDetector::sphereAndSphere(*static_cast<CollisionSphere*>(a.colliderPtr), *static_cast<CollisionSphere*>(b.colliderPtr), d);
    
    if (a.kind == ShapeKind::Box && b.kind == ShapeKind::Box)
        return CollisionDetector::boxAndBox(*static_cast<CollisionBox*>(a.colliderPtr), *static_cast<CollisionBox*>(b.colliderPtr), d);
    
    const PhysicsRegistration& box    = (a.kind == ShapeKind::Box) ? a : b;
    const PhysicsRegistration& sphere = (a.kind == ShapeKind::Box) ? b : a;
    return CollisionDetector::boxAndSphere(*static_cast<CollisionBox*>(box.colliderPtr), *static_cast<CollisionSphere*>(sphere.colliderPtr), d);
}

Coverage PhysicsWorld::buildContacts()
{
    for (PhysicsRegistration& r : regs_) r.colliderPtr->calculateInternals();

    data_.reset((unsigned)contacts_.size());
    Coverage coverage = Coverage::Complete;

    for (std::size_t i = 0; i < regs_.size(); ++i) 
        {
        const bool fixedI = isFixed(regs_[i]);

        for (std::size_t j = i + 1; j < regs_.size(); ++j) 
        {
            if (fixedI && isFixed(regs_[j])) continue;
            if (!data_.hasMoreContacts()) { coverage = Coverage::Incomplete; continue; }
            detectPair(regs_[i], regs_[j], &data_);
        }

        if (fixedI) continue;
        for (CollisionPlane* p : planes_) 
            {
            if (!data_.hasMoreContacts())
            {
                coverage = Coverage::Incomplete; continue;
            }
            if (regs_[i].kind == ShapeKind::Sphere)
                CollisionDetector::sphereAndHalfSpace(*static_cast<CollisionSphere*>(regs_[i].colliderPtr), *p, &data_);
            else
                CollisionDetector::boxAndHalfSpace(*static_cast<CollisionBox*>(regs_[i].colliderPtr), *p, &data_);
        }
    }
    return coverage;
}

unsigned PhysicsWorld::detectContacts()
{
    lastCoverage_ = buildContacts();
    return data_.contactCount;
}

void PhysicsWorld::step(real dt)
{
    for (PhysicsRegistration& r : regs_)
        if (!isFixed(r))
        {
            r.bodyPtr->integrate(dt); ++integrations_;
        }
    
    lastCoverage_ = buildContacts();
    
    observer_.beginStep();
    resolver_.resolveContacts(data_.contactArray, data_.contactCount, dt);
    
    for (PhysicsRegistration& r : regs_) 
    {
        r.bodyPtr->calculateDerivedData();
        r.colliderPtr->calculateInternals();
    }
    
    std::vector<CollisionEvent> events;
    generator_.generate(observer_.snapshots(), lastCoverage_, stepIndex_++, events);
    
    dispatching_ = true;
    dispatcher_.publish(events);
    dispatching_ = false;
    std::vector<EntityId> pending;
    pending.swap(pendingUnregister_);
    for (EntityId id : pending) unregisterObject(id);
}