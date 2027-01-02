#pragma once
#include "../../../../../../EngineMinimal.h"

struct FSSAOConstantBuffer
{
    FSSAOConstantBuffer();
    
    XMFLOAT4X4 projectionMatrix;
    XMFLOAT4X4 inverseProjectionMatrix;
    XMFLOAT4X4 texprojectionMatrix;
    
    float occlusionRadius;
    float occlusionStart;
    float occlusionEnd;
    float obscurationThreshold;
    
    XMFLOAT4 sampleVolumeBuffer[14];
};