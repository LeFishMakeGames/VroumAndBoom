#pragma once
#include "InputSnapshot.h"
#include "raylib.h"

class InputController
{
public:
    InputSnapshot capture();
};

namespace Input
{
    InputController& Controller();
    InputSnapshot& Current();
    void Update();
    const InputSnapshot& Get();
}