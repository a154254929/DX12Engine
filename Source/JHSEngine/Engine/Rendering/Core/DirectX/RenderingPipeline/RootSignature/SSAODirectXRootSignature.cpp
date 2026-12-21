#include "SSAODirectXRootSignature.h"

FSSAODirectXRootSignature::FSSAODirectXRootSignature()
{
}

void FSSAODirectXRootSignature::PreDraw(float deltaTime)
{
    Super::PreDraw(deltaTime);
}

void FSSAODirectXRootSignature::Draw(float deltaTime)
{
}

void FSSAODirectXRootSignature::PostDraw(float deltaTime)
{
}

void FSSAODirectXRootSignature::BuildRootSignature(UINT inTextureNum, UINT inTextureCubemapNum)
{

    //构建根签名
    CD3DX12_ROOT_PARAMETER rootParam[1];


    //NormalBuffer srv描述表
    CD3DX12_DESCRIPTOR_RANGE descriptorNormalTextureSRV;
    descriptorNormalTextureSRV.Init(
        D3D12_DESCRIPTOR_RANGE_TYPE_SRV,
        1,
        0
    );

    // rootParam[0].InitAsConstantBufferView(0);   
    
    /***********************贴图************************/
    //shadowCubeMap
    rootParam[0].InitAsDescriptorTable(1, &descriptorNormalTextureSRV, D3D12_SHADER_VISIBILITY_ALL);
    
    //构建静态采样
    staticSamplerObject.BuildStaticSample();

    CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc(
        1,  //数量
        rootParam,
        staticSamplerObject.GetSize(),    //数量
        staticSamplerObject.GetData(),    //实际指针
        D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT
    );

    //创建
    ComPtr<ID3DBlob> serializeRootSignature;
    ComPtr<ID3DBlob> errorBlob;
    D3D12SerializeRootSignature(
        &rootSignatureDesc,
        D3D_ROOT_SIGNATURE_VERSION_1,
        serializeRootSignature.GetAddressOf(),
        errorBlob.GetAddressOf()
    );
    if (errorBlob)
    {
        Engine_Log_Error("%s", (char*)errorBlob->GetBufferPointer());
    }
    //创建
    GetD3dDevice()->CreateRootSignature(
        0,
        serializeRootSignature->GetBufferPointer(),
        serializeRootSignature->GetBufferSize(),
        IID_PPV_ARGS(&rootSignature)
    );
}
