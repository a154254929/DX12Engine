#include "AOCommon.hlsl"
#include "AOFunctionLibrary.hlsl"

static const float2 textureCoordinatex[6] = {
    float2(0.0f, 1.0f),
    float2(0.0f, 0.0f),
    float2(1.0f, 0.0f),
    float2(0.0f, 1.0f),
    float2(1.0f, 0.0f),
    float2(1.5f, 1.0f)
};

struct Attribute
{
    float4 position : SV_POSITION;
    float3 viewPosition : TEXCOORD1;
    float2 uv : TEXCOORD;
};

Attribute VertexShaderSSAO(uint vertexID : SV_VertexID)
{
    Attribute output = (Attribute)0;
    
    output.uv = textureCoordinatex[vertexID];
    
    float4 ndcPosition = float4(output.uv.x * 2.0f - 1.0f, 1.0f - output.uv.y * 2.0f, 0.0f, 1.0f);
    output.position = ndcPosition;
    float4 positionH = mul(ndcPosition, InverseProjectionMatrix);
    output.viewPosition = positionH.xyz / positionH.w;
    
    return output;
}

float4 PixelShaderSSAO(Attribute input) : SV_TARGET
{
    float3 normal = normalize(NormalBuffer.SampleLevel(Point_Sampler, input.uv, 0.0f).xyz * 2.0f - 1.0f);
    float ndcDepth = DepthBuffer.SampleLevel(Point_Sampler, input.uv, 0.0f);
    float viewDepthA = DepthNDCSpaceToViewSpace(ndcDepth);
    
    //视口空间下
    float3 viewPositionA = (viewDepthA / input.viewPosition.z) * input.viewPosition;
    
    //环境光方向[0, 1]
    float3 ambientLightDirection = NoiseBuffer.SampleLevel(Point_Sampler, input.uv, 0.0f);
    ambientLightDirection = ambientLightDirection * 2.0f - 1.0f;
    
    float occlusionValue = 0.f;
    for (int i = 0; i < SAMPLER_VOLUME_NUM; ++i)
    {
        float3 ambientLightReflect = reflect(SampleVolumeBuffer[i].xyz, ambientLightDirection);
        
        float signValue = sign(dot(ambientLightReflect, normal));
        
        float3 viewPositionB = viewPositionA + ambientLightReflect * OcclusionRadius * signValue;
        
        float4 texProjectionPositionC = mul(float4(viewPositionB, 1.0f), TexprojectionMatrix);
        texProjectionPositionC /= texProjectionPositionC.w;
        float ndcDepthC = DepthBuffer.SampleLevel(Point_Sampler, texProjectionPositionC.xy * 0.5f + 0.5f, 0.0f);
        float viewDepthC = DepthNDCSpaceToViewSpace(ndcDepthC);
        float3 viewPositionC = (viewDepthC / viewPositionB.z) * viewPositionB;

        float depthDistance = viewPositionA.z - viewPositionC.z;
        
        float NoAO = saturate(dot(normal, viewPositionC - viewPositionA));
        
        occlusionValue += NoAO * OcclusionFunction(depthDistance);
    }
    
    float accessibility = 1.0f - occlusionValue / SAMPLER_VOLUME_NUM;
    
    return float4(accessibility.xxx, 1.0f);
    //return float4(normal, 1.0f);
    //return float4(linearDepth.xxx, 1.0f);
    //return float4(noise, 1.0f);
}