#pragma once
#include "../../../../../../EngineMinimal.h"

struct FSSAOConstantBuffer
{
    FSSAOConstantBuffer();
    
    XMFLOAT4X4 projectionMatrix;
    XMFLOAT4X4 inverseProjectionMatrix;
    XMFLOAT4X4 texprojectionMatrix;
    
    XMFLOAT4 sampleVolumeBuffer[14];
};