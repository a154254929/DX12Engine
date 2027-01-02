#pragma once
#include "Core/RenderBuffer.h"

extern std::shared_ptr<class FBufferRenderTarget> depthBufferRenderTarget;

namespace DepthBuffer
{
    void BuildDepthBufferDescriptors(
        D3D12_CPU_DESCRIPTOR_HANDLE cpuSRVDesHeapStart,
        D3D12_GPU_DESCRIPTOR_HANDLE gpuSRVDesHeapStart,
        int CBVDescriptorSize,
        int inOffset
    );
    
    void CreateDepthBufferSRV(
        ID3D12Device* inD3dDevice,
        ID3D12Resource* inDepthStencilBuffer
    );
}
