#include "InputController.h"

#include <algorithm>

static InputSnapshot snap;

InputSnapshot InputController::Capture()
{
    if (snap.view && IsKeyPressed(KEY_C))
    {
        snap.view = false;
    }
    else if (IsKeyPressed(KEY_C))
    {
        snap.view = true;
    }

    snap.mouseRDown = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);

    snap.delta = GetMouseDelta();
    snap.lookX = snap.delta.x;
    snap.lookY = snap.delta.y;
    snap.scroll = GetMouseWheelMove();

    const float dt = GetFrameTime();
    constexpr float TURN_SPEED = 90.0f;
    constexpr float POWER = 15.0f;
    
    if (IsKeyDown(KEY_A)) snap.yaw   -= TURN_SPEED * dt;
    if (IsKeyDown(KEY_D)) snap.yaw   += TURN_SPEED * dt;

    if (IsKeyDown(KEY_W)) snap.pitch += TURN_SPEED * dt;
    if (IsKeyDown(KEY_S)) snap.pitch -= TURN_SPEED * dt;

    if (IsKeyDown(KEY_E)) snap.speed += POWER * dt;
    if (IsKeyDown(KEY_Q)) snap.speed -= POWER * dt;

    snap.pitch = std::clamp(snap.pitch, -15.0f, 75.0f);
    snap.speed = std::clamp(snap.speed, 5.0f, 200.0f);

    snap.projectileSlot = 0;
    if (IsKeyPressed(KEY_ONE)) snap.projectileSlot = 1;
    if (IsKeyPressed(KEY_TWO)) snap.projectileSlot = 2;

    snap.fire = IsKeyPressed(KEY_SPACE);

    return snap;
}

InputController& Input::Controller()
{
    static InputController controller;
    return controller;
}

InputSnapshot& Input::Current()
{
    static InputSnapshot current;
    return current;
}

void Input::Update()
{
    Current() = Controller().Capture();
}

const InputSnapshot& Input::Get()
{
    return Current();
}