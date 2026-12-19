#include "Light.hlsl"
#include "ShaderCommon.hlsl"
#include "ShaderFunctionLibrary.hlsl"
#include "Material.hlsl"
#include "BRDF.hlsl"
#include "SkyFunction.hlsl"
#include "ShadowFunction.hlsl"


struct Varying
{
    float3 position : POSITION;
    float3 normal : NORMAL;
    float3 utangent : TANGENT;
    float3 vtangent : BITANGENT;
    float2 texcoord : TEXCOORD;
};

struct Attribute
{
    float4 position : SV_POSITION;
    float4 worldPosition : TEXCOORD1;
    float3 normal : NORMAL;
    float3 utangent : TANGENT;
    float2 uv : TEXCOORD;
};

struct PixelOutput
{
    float4 normal : SV_TARGET0;
};

Attribute VertexShaderUnlit(Varying input)
{
    Attribute output = (Attribute)0;
    output.worldPosition = mul(float4(input.position, 1), WorldMatrix);
    output.position = mul(output.worldPosition, ViewProjectionMatrix);
    output.normal = input.normal;
    output.utangent = input.utangent;
    //output.normal = normalize(mul(input.normal, (float3x3) WorldMatrix)) * .5 + .5;
    //output.normal = input.normal;
	
    //uv坐标
    float4 myTexcoord = mul(float4(input.texcoord, 0.f, 1.0f), ObjectTextureTransform);
    output.uv = myTexcoord.xy;
    return output;
}

PixelOutput PixelShaderUnlit(Attribute input) : SV_TARGET
{
    PixelOutput output = (PixelOutput)0;
    
    float3 worldNormal = normalize(mul(input.normal, (float3x3) NormalWorldMatrix));
    output.normal = float4(worldNormal * .5 + .5, 0.0);
    
    return output;
    
}