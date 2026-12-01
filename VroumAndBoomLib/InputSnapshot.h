#pragma once
#include "raylib.h"


struct InputSnapshot
{
    //souris
    Vector2 delta = {0.0f,0.0f};
    float lookX = 0.0f;
    float lookY = 0.0f;
    float scroll = 0.0f;
    
    bool mouseRDown = false;
    
    //camera
    bool view = true;
    
    //aim
    float yaw = 0.f;
    float pitch = 0.f;
    float speed = 0.f;
    bool  fire = false;
    
};
