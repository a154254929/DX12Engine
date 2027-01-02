
SamplerState Point_Sampler : register(s0);
SamplerState Anisotropic_Sampler : register(s1);
SamplerComparisonState Shadow_Sampler : register(s2);
SamplerState Depth_Sampler : register(s3);

Texture2D NormalBuffer : register(t0);
Texture2D DepthBuffer : register(t1);

cbuffer CBufferSSAOView : register(b0)
{
    float4x4 ProjectionMatrix;
    float4x4 InverseProjectionMatrix;
    float4x4 TexprojectionMatrix;
}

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
    float linearDepth = DepthBuffer.SampleLevel(Point_Sampler, input.uv, 0.0f);
    float3 viewPosition = input.viewPosition;
    
    //return float4(1.0f, 1.0f, 1.0f, 1.0f);
    //return float4(normal, 1.0f);
    return float4(linearDepth.xxx, 1.0f);
}