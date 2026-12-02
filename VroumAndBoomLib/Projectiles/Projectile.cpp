#include "Projectile.h"


#if __has_include("PhysicsWorld.h")
#include "PhysicsWorld.h"
#define SIEGELAB_HAS_PHYSICS_WORLD 1
#endif

namespace
{
    constexpr cyclone::real kGravityY = -9.81;
    constexpr cyclone::real kMaxLifetimeSeconds = 10.0;
}

void Projectile::ApplyParameters(float mass, float radius,
                                 float linearDamping, float angularDamping,
                                 Color drawColor)
{
    body.setMass(mass);
    body.setDamping(linearDamping, angularDamping);

    const cyclone::real i = 0.4 * mass * radius * radius;
    cyclone::Matrix3 tensor;
    tensor.setDiagonal(i, i, i);
    body.setInertiaTensor(tensor);

    sphere.radius = radius;
    color = drawColor;
}

void Projectile::Fire(const ShotSettings& settings)
{
    ConfigurePhysics();

    cyclone::Vector3 direction(settings.direction.x,
                               settings.direction.y,
                               settings.direction.z);
    direction.normalise();

    body.setPosition(settings.origin.x, settings.origin.y, settings.origin.z);
    body.setVelocity(direction * settings.speed);
    body.setOrientation(1.0, 0.0, 0.0, 0.0);
    body.setRotation(0.0, 0.0, 0.0);
    body.setAcceleration(0.0, kGravityY, 0.0);
    body.setCanSleep(true);
    body.setAwake(true);
    body.clearAccumulators();
    body.calculateDerivedData();

    sphere.body = &body;
    sphere.calculateInternals();
    age = 0.0;
}

void Projectile::RegisterPhysics(PhysicsWorld& world)
{
#ifdef SIEGELAB_HAS_PHYSICS_WORLD
    world.registerSphere(id, &body, &sphere);
#else
    (void)world;
#endif
}

void Projectile::Integrate(cyclone::real dt)
{
    age += dt;
    body.integrate(dt);
    sphere.calculateInternals();
}

bool Projectile::IsExpired() const
{
    return age >= kMaxLifetimeSeconds;
}

void Projectile::RefreshTransforms()
{
    body.calculateDerivedData();
    sphere.calculateInternals();
}

Vector3 Projectile::GetPosition() const
{
    const cyclone::Vector3 p = body.getPosition();
    return { (float)p.x, (float)p.y, (float)p.z };
}

void Projectile::Draw()
{
    const Vector3 center = GetPosition();

    DrawSphere(center, (float)sphere.radius, color);
    DrawSphereWires(center, (float)sphere.radius, 8, 8, BLACK);
}