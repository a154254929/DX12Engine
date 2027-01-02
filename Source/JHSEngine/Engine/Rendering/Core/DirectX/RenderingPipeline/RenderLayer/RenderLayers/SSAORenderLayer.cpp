#include "SSAORenderLayer.h"
#include "../../PipelineState/DirectXPipelineState.h"
#include "../../Geometry/GeometryMap.h"

FSSAORenderLayer::FSSAORenderLayer()
{
    renderPriority = 2550;
}

void FSSAORenderLayer::Draw(float deltaTime)
{
    ResetPSO();
    
    GetGraphicsCommandList()->IASetVertexBuffers(0, 0, nullptr);
    GetGraphicsCommandList()->IASetIndexBuffer(nullptr);
    GetGraphicsCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    GetGraphicsCommandList()->DrawInstanced(6, 1, 0, 0);
}

void FSSAORenderLayer::BuildShader()
{
    std:: wstring shaderPath = BuildShadersPaths(L"AO\\SSAO");
    vertexShader.BuildShaders(
        shaderPath,
        "VertexShaderSSAO",
        "vs_5_1",
        NULL
    );
    pixelShader.BuildShaders(
        shaderPath,
        "PixelShaderSSAO",
        "ps_5_1",
        NULL
    );
    directXPipelineState->BindShader(vertexShader, pixelShader);

    //输入布局
    inputElementDesc.clear();
    directXPipelineState->BindInputLayout(inputElementDesc.data(), inputElementDesc.size());
}

void FSSAORenderLayer::BuildPSO()
{
    Super::BuildPSO();
    //构建管线
    D3D12_GRAPHICS_PIPELINE_STATE_DESC& psoGPSDesc = directXPipelineState->GetGPSDesc();
    psoGPSDesc.DepthStencilState.DepthEnable = false;
    psoGPSDesc.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
    psoGPSDesc.RTVFormats[0] = DXGI_FORMAT_R16_UNORM;
    psoGPSDesc.SampleDesc.Count = 1;
    psoGPSDesc.SampleDesc.Quality = 0;
    psoGPSDesc.DSVFormat = DXGI_FORMAT_UNKNOWN;
    
    directXPipelineState->Build(EPipelineState::SSAO);
}

void FSSAORenderLayer::ResetPSO()
{
    directXPipelineState->ResetPSO(SSAO);
}
