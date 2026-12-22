#include "SSAOType.h"

#include "Engine/Math/EngineMath.h"

FSSAOConstantBuffer::FSSAOConstantBuffer()
    : projectionMatrix(EngineMath::IdentityMatrix4x4())
    , inverseProjectionMatrix(EngineMath::IdentityMatrix4x4())
    , texprojectionMatrix(EngineMath::IdentityMatrix4x4())
{
}
