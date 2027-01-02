#include "DepthBuffer.h"

#include "../RenderTarget/BufferRenderTarget.h"

std::shared_ptr<FBufferRenderTarget> depthBufferRenderTarget = std::make_shared<FBufferRenderTarget>();

namespace DepthBuffer
{
    void DepthBuffer::BuildDepthBufferDescriptors(
        D3D12_CPU_DESCRIPTOR_HANDLE cpuSRVDesHeapStart,
        D3D12_GPU_DESCRIPTOR_HANDLE gpuSRVDesHeapStart,
        int CBVDescriptorSize,
        int inOffset
    )
    {
        depthBufferRenderTarget->GetCPUSRVOffset() = CD3DX12_CPU_DESCRIPTOR_HANDLE(
            cpuSRVDesHeapStart,
            inOffset,
            CBVDescriptorSize
        );
        
        depthBufferRenderTarget->GetGPUSRVOffset() = CD3DX12_GPU_DESCRIPTOR_HANDLE(
            gpuSRVDesHeapStart,
            inOffset,
            CBVDescriptorSize
        );
    }

    void CreateDepthBufferSRV(ID3D12Device* inD3dDevice, ID3D12Resource* inDepthStencilBuffer)
    {
        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
        srvDesc.Texture2D.MostDetailedMip = 0;
        srvDesc.Texture2D.MipLevels = 1;
        
        inD3dDevice->CreateShaderResourceView(
            inDepthStencilBuffer,
            &srvDesc,
            depthBufferRenderTarget->GetCPUSRVOffset()
        );
    }
}
