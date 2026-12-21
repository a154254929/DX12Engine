#pragma once
#include "Core/DirectXRootSignature.h"

struct FSSAODirectXRootSignature : public FDirectXRootSignature
{
private:
    typedef FDirectXRootSignature Super;
    
public:
    FSSAODirectXRootSignature();

    virtual void BuildRootSignature(UINT inTexture2DNum = 1, UINT inTextureCubemapNum = 1);

    virtual void PreDraw(float deltaTime);
    virtual void Draw(float deltaTime);
    virtual void PostDraw(float deltaTime);

};