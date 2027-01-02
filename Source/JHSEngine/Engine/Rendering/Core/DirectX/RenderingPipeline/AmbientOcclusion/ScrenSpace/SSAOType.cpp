#include "SSAOType.h"

#include "Engine/Math/EngineMath.h"

FSSAOConstantBuffer::FSSAOConstantBuffer()
    : projectionMatrix(EngineMath::IdentityMatrix4x4())
    , inverseProjectionMatrix(EngineMath::IdentityMatrix4x4())
    , texprojectionMatrix(EngineMath::IdentityMatrix4x4())
{
    occlusionRadius = .5f;
    occlusionStart = .2f;
    occlusionEnd = 1.f;
    obscurationThreshold = 0.05f;
}
