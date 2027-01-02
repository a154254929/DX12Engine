#pragma once
#include "Core/RenderBuffer.h"

class FNoiseBuffer : public FRenderBuffer
{
    typedef FRenderBuffer Super;
public:
    FNoiseBuffer();
    
    virtual void Init(
        FGeometryMap* inGeometryMap,
        FDirectXPipelineState* inDirectXPipelineState,
        FRenderLayerManager* inRenderLayerManager
    ) override;
    
    virtual void Init(int inWidth, int inHeight) override;
    
    void Draw(float deltaTime);
    
    virtual void BuildDescriptors();
    virtual void BuildRenderTargetRTV();
    virtual void BuildSRVDescriptors();
    virtual void BuildRTVDescriptors();
    
    virtual void BuildUploadBuffer(const CD3DX12_RESOURCE_DESC& inResourceDesc, ComPtr<ID3D12Resource>& inResource);
    D3D12_SUBRESOURCE_DATA GetSubresourceData(XMCOLOR* inBuffer, int inWidth, int inHeight);
    void UpdateToDefaultResource(
        UINT numSubresources,
        const D3D12_SUBRESOURCE_DATA& inSubresource,
        ComPtr<ID3D12Resource>& inResource
    );
protected:
    virtual void BuildRenderTargetBuffer(ComPtr<ID3D12Resource>& outResource);
    
protected:
    ComPtr<ID3D12Resource> noiseMapUploadBuffer;
};