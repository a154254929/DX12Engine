#ifndef AOFUNCTIONLIBRARY_HLSL
#define AOFUNCTIONLIBRARY_HLSL

#include "SSAOCommon.hlsl"

//深度的逆运算
float DepthNDCSpaceToViewSpace(float inDepthNDC)
{
    float b = ProjectionMatrix[3][2];
    float a = ProjectionMatrix[2][2];
    
    return b / (inDepthNDC - a);
}

#endif