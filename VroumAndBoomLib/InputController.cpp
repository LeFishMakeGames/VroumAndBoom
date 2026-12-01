#include "InputController.h"

#include <algorithm>

static InputSnapshot snap;

InputSnapshot InputController::capture()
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
    const float turnSpeed = 90.0f;
    const float power = 15.0f;

    if (IsKeyDown(KEY_LEFT)) snap.yaw   += turnSpeed * dt;
    if (IsKeyDown(KEY_RIGHT)) snap.yaw   -= turnSpeed * dt;

    if (IsKeyDown(KEY_UP)) snap.pitch += turnSpeed * dt;
    if (IsKeyDown(KEY_DOWN)) snap.pitch -= turnSpeed * dt;

    if (IsKeyDown(KEY_PAGE_UP)) snap.speed += power * dt;
    if (IsKeyDown(KEY_PAGE_DOWN)) snap.speed -= power * dt;

    snap.pitch = std::clamp(snap.pitch, -15.0f, 75.0f);
    snap.fire  = IsKeyPressed(KEY_SPACE);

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
    Current() = Controller().capture();
}

const InputSnapshot& Input::Get()
{
    return Current();
}