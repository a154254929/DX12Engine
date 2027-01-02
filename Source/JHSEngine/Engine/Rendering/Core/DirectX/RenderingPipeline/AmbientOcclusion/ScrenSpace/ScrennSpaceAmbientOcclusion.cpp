#include "ScrennSpaceAmbientOcclusion.h"

#include "SSAOType.h"
#include "Engine/Component/Mesh/Core/MeshComponentType.h"
#include "Engine/Core/Viewport/ViewportInfo.h"
#include "../../RenderLayer/RenderLayerManager.h"
#include "../../RenderTarget/BufferRenderTarget.h"
#include "../../RenderBuffer/DepthBuffer.h"
#include "../../Geometry/GeometryMap.h"

FScreenSpaceAmbientOcclusion::FScreenSpaceAmbientOcclusion()
{
    renderLayerManager = NULL;
}

void FScreenSpaceAmbientOcclusion::Init(
    FGeometryMap* inGeometryMap,
    FDirectXPipelineState* inDirectXPipelineState,
    FRenderLayerManager* inRenderLayerManager
)
{
    normalBuffer.Init(inGeometryMap, inDirectXPipelineState, inRenderLayerManager);
    ambientBuffer.Init(inGeometryMap, inDirectXPipelineState, inRenderLayerManager);
    noiseBuffer.Init(inGeometryMap, inDirectXPipelineState, inRenderLayerManager);
    
    renderLayerManager = inRenderLayerManager;
    geometryMap = inGeometryMap;
}

void FScreenSpaceAmbientOcclusion::Init(int inWidth, int inHeight)
{
    normalBuffer.Init(inWidth, inHeight);
    ambientBuffer.Init(inWidth / 2.f, inHeight / 2.f);
    noiseBuffer.Init(inWidth, inHeight);
}

void FScreenSpaceAmbientOcclusion::Draw(float deltaTime)
{
    normalBuffer.Draw(deltaTime);
    ambientBuffer.Draw(deltaTime);
    noiseBuffer.Draw(deltaTime);
    
    ssaoRootSignature.PreDraw(deltaTime);
    
    if (auto bufferRenderTarget = dynamic_cast<FBufferRenderTarget*>(ambientBuffer.GetRenderTarget().get()))
    {
        auto renderTargetViewport = bufferRenderTarget->GetViewport();
        auto renderTargetScissorRect = bufferRenderTarget->GetScissorRect();
        
        GetGraphicsCommandList()->RSSetViewports(1, &renderTargetViewport);
        GetGraphicsCommandList()->RSSetScissorRects(1, &renderTargetScissorRect);
        
        //指向那个资源 转换状态
        CD3DX12_RESOURCE_BARRIER resourceBarrierPresent = CD3DX12_RESOURCE_BARRIER::Transition(
            bufferRenderTarget->GetRenderTaget(),
            D3D12_RESOURCE_STATE_GENERIC_READ,
            D3D12_RESOURCE_STATE_RENDER_TARGET
        );
        GetGraphicsCommandList()->ResourceBarrier(1, &resourceBarrierPresent);
        
        const float defaultClearColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GetGraphicsCommandList()->ClearRenderTargetView(
            bufferRenderTarget->GetCPURenderTargetView(),
            defaultClearColor,
            0,
            nullptr
        );
        
        GetGraphicsCommandList()->OMSetRenderTargets(
            1,
            &bufferRenderTarget->GetCPURenderTargetView(),
            true,
            nullptr
        );
        
        GetGraphicsCommandList()->SetGraphicsRootConstantBufferView(
            0,
            ssaoConstantBufferView.GetBuffer()->GetGPUVirtualAddress()
        );
        
        if (std::shared_ptr<FRenderTarget> normalRenderTarget = normalBuffer.GetRenderTarget())
        {
            GetGraphicsCommandList()->SetGraphicsRootDescriptorTable(1, normalRenderTarget->GetGPUSRVOffset());
        }
        
        //Depth
        GetGraphicsCommandList()->SetGraphicsRootDescriptorTable(2, depthBufferRenderTarget->GetGPUSRVOffset());
        
        //Noise
        if (std::shared_ptr<FRenderTarget> noiseRenderTarget = noiseBuffer.GetRenderTarget())
        {
            GetGraphicsCommandList()->SetGraphicsRootDescriptorTable(3, noiseRenderTarget->GetGPUSRVOffset());
        }
        
        renderLayerManager->Draw(EMeshRenderLayerType::RENDERLAYER_SSAO, deltaTime);
        
        //指向那个资源 转换其状态
        CD3DX12_RESOURCE_BARRIER resourceBarrierPresentRenderTarget = CD3DX12_RESOURCE_BARRIER::Transition(
            bufferRenderTarget->GetRenderTaget(),
            D3D12_RESOURCE_STATE_RENDER_TARGET,
            D3D12_RESOURCE_STATE_GENERIC_READ
        );
        GetGraphicsCommandList()->ResourceBarrier(1, &resourceBarrierPresentRenderTarget);
    }
}

void FScreenSpaceAmbientOcclusion::UpdateCalculations(float deltaTime, const FViewportInfo& inViewportInfo)
{
    normalBuffer.UpdateCalculations(deltaTime, inViewportInfo);
    ambientBuffer.UpdateCalculations(deltaTime, inViewportInfo);
    noiseBuffer.UpdateCalculations(deltaTime, inViewportInfo);
    
    UpdateSSAOConstantBuffer(deltaTime, inViewportInfo);
}

void FScreenSpaceAmbientOcclusion::UpdateSSAOConstantBuffer(float deltaTime, const FViewportInfo& inViewportInfo)
{
    FSSAOConstantBuffer ssaoConstantBuffer;
    
    ssaoConstantBuffer.projectionMatrix = inViewportInfo.projectMatrix;
    
    XMMATRIX projectMatrixRTX = XMLoadFloat4x4(&inViewportInfo.projectMatrix);
    XMVECTOR projectDeterminant = XMMatrixDeterminant(projectMatrixRTX);
    XMMATRIX inversiveProjectionMatrix = XMMatrixInverse(&projectDeterminant, projectMatrixRTX);
    XMStoreFloat4x4(&ssaoConstantBuffer.inverseProjectionMatrix, XMMatrixTranspose(inversiveProjectionMatrix));
    
    XMMATRIX halfLambertMatrix(
        0.5f, 0.0f, 0.0f, 0.0f,
        0.0f, -0.5f, 0.0f, 0.0f,
        0.0f, 0.00f, 1.0f, 0.0f,
        0.5f, 0.5f, 0.0f, 1.0f
    );
    XMMATRIX texProjectionMatrix = XMMatrixMultiply(projectMatrixRTX, halfLambertMatrix);
    XMStoreFloat4x4(&ssaoConstantBuffer.texprojectionMatrix, XMMatrixTranspose(texProjectionMatrix));
    
    sampleVolumeBuffer.Update(ssaoConstantBuffer.sampleVolumeBuffer);
    
    ssaoConstantBufferView.Update(0, &ssaoConstantBuffer);
}

void FScreenSpaceAmbientOcclusion::BuildDescriptors()
{
    //保证CPU GPU SRV
    BuildDepthBuffer();
    
    normalBuffer.BuildDescriptors();
    normalBuffer.BuildRenderTargetRTV();
    normalBuffer.BuildSRVDescriptors();
    normalBuffer.BuildRTVDescriptors();
    
    ambientBuffer.BuildDescriptors();
    ambientBuffer.BuildRenderTargetRTV();
    ambientBuffer.BuildSRVDescriptors();
    ambientBuffer.BuildRTVDescriptors();
    
    noiseBuffer.BuildDescriptors();
    noiseBuffer.BuildRenderTargetRTV();
    noiseBuffer.BuildSRVDescriptors();
    noiseBuffer.BuildRTVDescriptors();
}

void FScreenSpaceAmbientOcclusion::Build()
{
    ssaoRootSignature.BuildRootSignature();
    
    BuildSSAOConstantBuffer();
    
    BindBuildPSO();
}

void FScreenSpaceAmbientOcclusion::BindBuildPSO()
{
    if (renderLayerManager != NULL)
    {
        if (std::shared_ptr<FRenderLayer> renderLayer = renderLayerManager->FindByRenderLayer(EMeshRenderLayerType::RENDERLAYER_SSAO))
        {
            renderLayer->buildPSODelegate.Bind(
                this,
                &FScreenSpaceAmbientOcclusion::BuildPSO
            );
        }
    }
}

void FScreenSpaceAmbientOcclusion::BuildPSO(D3D12_GRAPHICS_PIPELINE_STATE_DESC& outPSODesc)
{
    outPSODesc.pRootSignature = ssaoRootSignature.GetRootSignature();
}

void FScreenSpaceAmbientOcclusion::BuildSSAOConstantBuffer()
{
    ssaoConstantBufferView.CreateConstant(
        sizeof(FSSAOConstantBuffer),
        1
    );
}

void FScreenSpaceAmbientOcclusion::SSAOSaveToSSAOBuffer()
{
    // GetGraphicsCommandList()->SetGraphicsRootDescriptorTable(
    //     9,
    //     normalBuffer.GetRenderTarget()->GetGPUSRVOffset()
    // );
    
    // GetGraphicsCommandList()->SetGraphicsRootDescriptorTable(
    //     9,
    //     depthBufferRenderTarget->GetGPUSRVOffset()
    // );
    
    GetGraphicsCommandList()->SetGraphicsRootDescriptorTable(
        9,
        ambientBuffer.GetRenderTarget()->GetGPUSRVOffset()
    );
}

void FScreenSpaceAmbientOcclusion::BuildDepthBuffer()
{
    UINT cpuSRVDescriptorSize = GetDescriptorHandleIncrementSizeByCBV_SRV_UAV();
    
    auto cpuSRVDesHeapStart = geometryMap->GetHeap()->GetCPUDescriptorHandleForHeapStart();
    auto gpuSRVDesHeapStart = geometryMap->GetHeap()->GetGPUDescriptorHandleForHeapStart();
        
    int offset = geometryMap->GetDrawTexture2DResourcesNumber()  //Texture2D
        + geometryMap->GetDrawTextureCubemapResourcesNumber()    //静态Cubemap
        + 1                                                      //动态Cubmap
        + geometryMap->GetDrawShadowMapResourcesNumber()         //shadowmap
        + 1                                         //shadowCubeMap
        + 1                                         //UI
        + 1;                                        //NormalBuffer
    
    DepthBuffer::BuildDepthBufferDescriptors(
        cpuSRVDesHeapStart,
        gpuSRVDesHeapStart,
        cpuSRVDescriptorSize,
        offset
    );
    
    DepthBuffer::CreateDepthBufferSRV(
        GetD3dDevice().Get(),
        GetDepthStencilBuffer()
    );
}
