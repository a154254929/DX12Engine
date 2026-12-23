#pragma once
#include "../Core/RenderLayer.h"

class FSSAORenderLayer : public FRenderLayer
{
    typedef FRenderLayer Super;
public:
    FSSAORenderLayer();
    
    virtual void Draw(float deltaTime);
    
    virtual void BuildShader();
    
    virtual int GetRenderLayerType() const {return 21;}
    
    virtual void BuildPSO();
    
    virtual void ResetPSO();
};