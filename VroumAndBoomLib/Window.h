#pragma once

class Window
{
public:
    
    int GetWidth() const
    {
        return screenWidth;
    }
    int GetHeight() const
    {
        return screenHeight;
    }
    
    const int screenWidth = 1080;
    const int screenHeight = 720;


};
