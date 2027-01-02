#include "NoiseBuffer.h"

#include "Engine/Component/Mesh/Core/MeshComponentType.h"
#include "../Geometry/GeometryMap.h"
#include "../RenderLayer/RenderLayerManager.h"
#include "../RenderTarget/BufferRenderTarget.h"
#include "Engine/Config/EngineRenderConfig.h"

FNoiseBuffer::FNoiseBuffer()
{
    format = DXGI_FORMAT_R8G8B8A8_UNORM;
}

void FNoiseBuffer::Init(FGeometryMap* inGeometryMap, FDirectXPipelineState* inDirectXPipelineState,
    FRenderLayerManager* inRenderLayerManager)
{
    Super::Init(inGeometryMap, inDirectXPipelineState, inRenderLayerManager);
}

void FNoiseBuffer::Init(int inWidth, int inHeight)
{
    Super::Init(inWidth, inHeight);
}

void FNoiseBuffer::Draw(float deltaTime)
{
    
}

void FNoiseBuffer::BuildDescriptors()
{
    D3D12_CPU_DESCRIPTOR_HANDLE cpuRTVDesAddr = geometryMap->GetHeap()->GetCPUDescriptorHandleForHeapStart();
    D3D12_GPU_DESCRIPTOR_HANDLE gpuSRVDesAddr = geometryMap->GetHeap()->GetGPUDescriptorHandleForHeapStart();
    
    UINT cbvDescSize = GetDescriptorHandleIncrementSizeByCBV_SRV_UAV();
    int offset = geometryMap->GetDrawTexture2DResourcesNumber()  //Texture2D
        + geometryMap->GetDrawTextureCubemapResourcesNumber()    //静态Cubemap
        + 1                                                      //动态Cubmap
        + geometryMap->GetDrawShadowMapResourcesNumber()         //shadowmap
        + 1                                         //shadowCubeMap
        + 1                                         //UI
        + 1                                         //NormalBuffer
        + 1;                                        //Depth
    
    renderTarget->GetCPUSRVOffset() = CD3DX12_CPU_DESCRIPTOR_HANDLE(
        cpuRTVDesAddr,
        offset,
        cbvDescSize
    );

    renderTarget->GetGPUSRVOffset() = CD3DX12_GPU_DESCRIPTOR_HANDLE(
        gpuSRVDesAddr,
        offset,
        cbvDescSize
    );
}

void FNoiseBuffer::BuildRenderTargetRTV()
{

}

void FNoiseBuffer::BuildSRVDescriptors()
{
    D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc;
    srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srvDesc.Format = format;
    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    
    srvDesc.Texture2D.MostDetailedMip = 0;
    srvDesc.Texture2D.MipLevels = 1;
    srvDesc.Texture2D.PlaneSlice = 0;
    
    GetD3dDevice()->CreateShaderResourceView(
        renderTarget->GetRenderTaget(),
        &srvDesc,
        renderTarget->GetCPUSRVOffset()
    );
}

void FNoiseBuffer::BuildRTVDescriptors()
{
    
}

void FNoiseBuffer::BuildUploadBuffer(const CD3DX12_RESOURCE_DESC& inResourceDesc, ComPtr<ID3D12Resource>& inResource)
{
    CD3DX12_HEAP_PROPERTIES heapProperties = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
    
    UINT numOfSubresources = inResourceDesc.MipLevels * inResourceDesc.DepthOrArraySize;
    UINT uploadBufferSize = GetRequiredIntermediateSize(inResource.Get(), 0, numOfSubresources);
    
    CD3DX12_RESOURCE_DESC resourceDesc = CD3DX12_RESOURCE_DESC::Buffer(uploadBufferSize);
    ANALYSIS_HRESULT(GetD3dDevice()->CreateCommittedResource(
        &heapProperties,
        D3D12_HEAP_FLAG_NONE,
        &resourceDesc,
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&noiseMapUploadBuffer)
    ));
    
    XMCOLOR colorBuffer[256 * 256] = {0};
    D3D12_SUBRESOURCE_DATA subresourceData = GetSubresourceData(colorBuffer, 256, 256);
    UpdateToDefaultResource(numOfSubresources, subresourceData, inResource);
}

D3D12_SUBRESOURCE_DATA FNoiseBuffer::GetSubresourceData(XMCOLOR* inBuffer, int inWidth, int inHeight)
{
    D3D12_SUBRESOURCE_DATA subresourceData;
    
    for (size_t y = 0; y < inHeight; y++)
    {
        for (size_t x = 0; x < inWidth; x++)
        {
            inBuffer[y * 256 + x] = XMCOLOR(
                get_float_random_static(),
                get_float_random_static(),
                get_float_random_static(),
                0.0f
            );
        }
    }
    
    subresourceData.pData = inBuffer;
    subresourceData.RowPitch = inWidth * sizeof(XMCOLOR);
    subresourceData.SlicePitch = inWidth * inHeight * sizeof(XMCOLOR);
    return subresourceData;
}

void FNoiseBuffer::UpdateToDefaultResource(
    UINT numSubresources,
    const D3D12_SUBRESOURCE_DATA& inSubresource,
    ComPtr<ID3D12Resource>& inResource
)
{
    auto copyDestDes = CD3DX12_RESOURCE_BARRIER::Transition(
        inResource.Get(),
        D3D12_RESOURCE_STATE_GENERIC_READ,
        D3D12_RESOURCE_STATE_COPY_DEST
    );
    GetGraphicsCommandList()->ResourceBarrier(1, &copyDestDes);
    
    UpdateSubresources(
        GetGraphicsCommandList().Get(),
        inResource.Get(),
        noiseMapUploadBuffer.Get(),
        0,
        0,
        numSubresources,
        const_cast<D3D12_SUBRESOURCE_DATA*>(&inSubresource)
    );
    
    auto readDestDes = CD3DX12_RESOURCE_BARRIER::Transition(
        inResource.Get(),
        D3D12_RESOURCE_STATE_COPY_DEST,
        D3D12_RESOURCE_STATE_GENERIC_READ
    );
    GetGraphicsCommandList()->ResourceBarrier(1, &readDestDes);
}

void FNoiseBuffer::BuildRenderTargetBuffer(ComPtr<ID3D12Resource>& outResource)
{
    CD3DX12_RESOURCE_DESC heapBufferDesc;
    memset(&heapBufferDesc, 0, sizeof(heapBufferDesc));
    heapBufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    heapBufferDesc.Alignment = 0;
    heapBufferDesc.Width = 256;
    heapBufferDesc.Height = 256;
    heapBufferDesc.DepthOrArraySize = 1;
    heapBufferDesc.Format = format;
    heapBufferDesc.MipLevels = 1;
    heapBufferDesc.SampleDesc.Count = 1;
    heapBufferDesc.SampleDesc.Quality = 0;
    heapBufferDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    heapBufferDesc.Flags = D3D12_RESOURCE_FLAG_NONE;
    
    CD3DX12_HEAP_PROPERTIES heapBufferProperties = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
    
    const float defaultClearColor[4] = { 1.0f, 1.0f, 1.0f, 0.0f };
    CD3DX12_CLEAR_VALUE clearValue(format, defaultClearColor);
    
    GetD3dDevice()->CreateCommittedResource(
        &heapBufferProperties,
        D3D12_HEAP_FLAG_NONE,
        &heapBufferDesc,
        D3D12_RESOURCE_STATE_GENERIC_READ,
        NULL,
        IID_PPV_ARGS(outResource.GetAddressOf())
    );
    
    BuildUploadBuffer(heapBufferDesc, outResource);
}
