#include "../../../../../../Interface/DirectXDeviceInterface.h"
#include "../../RenderBuffer/NormalBuffer.h"
#include "../../RenderBuffer/AmbientBuffer.h"
#include "../../RootSignature/SSAODirectXRootSignature.h"
#include "../../ConstantBuffer/ConstantBufferView.h"
#include "../../RenderBuffer/SampleVolumeBuffer.h"
#include "../../RenderBuffer/NoiseBuffer.h"

class FRenderLayer;

struct FScreenSpaceAmbientOcclusion
    : public IDirectXDeviceInterface_Struct
{
public:
    FScreenSpaceAmbientOcclusion();
    
    virtual void Init(
        FGeometryMap* inGeometryMap,
        FDirectXPipelineState* inDirectXPipelineState,
        FRenderLayerManager* inRenderLayerManager
    );
    
    virtual void Init(int inWidth, int inHeight);
    
    virtual void Draw(float deltaTime);
    virtual void UpdateCalculations(float deltaTime, const FViewportInfo& inViewportInfo);
    
    void UpdateSSAOConstantBuffer(float deltaTime, const FViewportInfo& inViewportInfo);
    
    void BuildDescriptors();
    
    virtual void Build();
    
    void BindBuildPSO();
    
    void BuildPSO(D3D12_GRAPHICS_PIPELINE_STATE_DESC& outPSODesc);
    
    void BuildSSAOConstantBuffer();
    
    void SSAOSaveToSSAOBuffer();
    
    void BuildDepthBuffer();
protected:
    FSSAODirectXRootSignature ssaoRootSignature;
    FNormalBuffer normalBuffer;
    FAmbientBuffer ambientBuffer;
    FSampleVolumeBuffer sampleVolumeBuffer;
    FNoiseBuffer noiseBuffer;
    
    FConstantBufferView ssaoConstantBufferView;
    
protected:
    FRenderLayerManager* renderLayerManager;
    FGeometryMap* geometryMap;                          //几何Map
};
