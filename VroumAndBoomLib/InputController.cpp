#include "InputController.h"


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





