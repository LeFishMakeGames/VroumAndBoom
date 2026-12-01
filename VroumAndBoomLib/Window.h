#pragma once

class Window
{
public:
    
    int getWidth() const
    {
        return screenWidth;
    }
    int getHeight() const
    {
        return screenHeight;
    }
    
    const int screenWidth = 1080;
    const int screenHeight = 720;


};
