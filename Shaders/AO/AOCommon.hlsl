#ifndef AO_COMMON_HLSL
#define AO_COMMON_HLSL
#ifndef SAMPLER_VOLUME_NUM
#define SAMPLER_VOLUME_NUM 14
#endif

SamplerState Point_Sampler : register(s0);
SamplerState Anisotropic_Sampler : register(s1);
SamplerComparisonState Shadow_Sampler : register(s2);
SamplerState Depth_Sampler : register(s3);

Texture2D NormalBuffer : register(t0);
Texture2D DepthBuffer : register(t1);
Texture2D NoiseBuffer : register(t2);

cbuffer CBufferSSAOView : register(b0)
{
    float4x4 ProjectionMatrix;
    float4x4 InverseProjectionMatrix;
    float4x4 TexprojectionMatrix;
    
    float OcclusionRadius;
    float OcclusionStart;
    float OcclusionEnd;
    float ObscurationThreshold;
    
    float4 SampleVolumeBuffer[SAMPLER_VOLUME_NUM];
}
#endif