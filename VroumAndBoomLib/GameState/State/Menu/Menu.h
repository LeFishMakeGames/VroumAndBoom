#pragma once
#include "../../MenuTemp.h"

class Menu : public menu_template
{
private : 
    int m_screenWidth;
    int m_screenHeight;
    
public:
    Menu(int screenWidth, int screenHeight);
    
    void Init() override;
    void Update(float dt) override;
    void Render(rectangle rect) override;
};
