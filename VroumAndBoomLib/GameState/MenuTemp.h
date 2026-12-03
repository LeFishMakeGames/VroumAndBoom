#pragma once
#include "../Window.h"
#include "raylib.h"




struct rectangle
{
    Window window;
    int Left = 0;
    int Top = 0;
    int Width = window.GetWidth();
    int Height = window.GetHeight();
};


class menu_template
{
    public:
    
    
    virtual void Init() = 0;
    virtual void Update(float dt) = 0;
    virtual void Render(rectangle rect) = 0;
    
};




