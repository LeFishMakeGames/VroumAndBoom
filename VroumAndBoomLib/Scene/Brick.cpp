#include "Brick.h"

#include "rlgl.h"
#include "physic/PhysicWorld.h"

namespace
{
    constexpr cyclone::real GRAVITY_Y = -9.81;
    constexpr cyclone::real LINEAR_DAMPING = 0.98;
    constexpr cyclone::real ANGULAR_DAMPING = 0.90;
}

void Brick::Init(EntityId entityId,
                 const Vector3& position,
                 const Vector3& halfExtents,
                 float mass,
                 Color drawColor)
{
    id = entityId;
    halfSize = halfExtents;
    brickMass = mass;
    color = drawColor;

    ConfigurePhysics();

    body.setPosition(position.x, position.y, position.z);
    body.setOrientation(1.0, 0.0, 0.0, 0.0);
    body.setVelocity(0.0, 0.0, 0.0);
    body.setRotation(0.0, 0.0, 0.0);
    body.setAcceleration(0.0, GRAVITY_Y, 0.0);
    body.setCanSleep(true);
    body.setAwake(true);
    body.clearAccumulators();
    body.calculateDerivedData();

    box.body = &body;
    box.calculateInternals();
}

void Brick::ConfigurePhysics()
{
    body.setMass(brickMass);
    body.setDamping(LINEAR_DAMPING, ANGULAR_DAMPING);

    const cyclone::real sx = static_cast<cyclone::real>(halfSize.x) * 2.0;
    const cyclone::real sy = static_cast<cyclone::real>(halfSize.y) * 2.0;
    const cyclone::real sz = static_cast<cyclone::real>(halfSize.z) * 2.0;

    const cyclone::real factor = static_cast<cyclone::real>(brickMass) / 12.0;
    cyclone::Matrix3 tensor;
    tensor.setDiagonal(
        factor * (sy * sy + sz * sz),
        factor * (sx * sx + sz * sz),
        factor * (sx * sx + sy * sy));
    body.setInertiaTensor(tensor);

    box.halfSize = cyclone::Vector3(halfSize.x, halfSize.y, halfSize.z);
}

void Brick::RegisterPhysics(PhysicsWorld& world)
{
    world.RegisterBox(id, body, box);
}

Vector3 Brick::GetPosition() const
{
    const cyclone::Vector3 p = body.getPosition();
    return { static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(p.z) };
}

void Brick::Draw()
{
    const cyclone::Matrix4& m = body.getTransform();
    const float glMatrix[16] = {
        static_cast<float>(m.data[0]), static_cast<float>(m.data[4]), static_cast<float>(m.data[8]),  0.0f,
        static_cast<float>(m.data[1]), static_cast<float>(m.data[5]), static_cast<float>(m.data[9]),  0.0f,
        static_cast<float>(m.data[2]), static_cast<float>(m.data[6]), static_cast<float>(m.data[10]), 0.0f,
        static_cast<float>(m.data[3]), static_cast<float>(m.data[7]), static_cast<float>(m.data[11]), 1.0f
    };

    const float wx = halfSize.x * 2.0f;
    const float wy = halfSize.y * 2.0f;
    const float wz = halfSize.z * 2.0f;

    rlPushMatrix();
    rlMultMatrixf(glMatrix);
    DrawCube({ 0.0f, 0.0f, 0.0f }, wx, wy, wz, color);
    DrawCubeWires({ 0.0f, 0.0f, 0.0f }, wx, wy, wz, BLACK);
    rlPopMatrix();
}
