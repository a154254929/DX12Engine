#pragma once
#include "../../../../../Interface/DirectXDeviceInterface.h"
#include "../../../../../Shader/Core/Shader.h"
#include "../RenderingPipelineType.h"

struct FDirectXPipelineState : public IDirectXDeviceInterface_Struct
{
public:
    FDirectXPipelineState();

    void PreDraw(float deltaTime);
    void Draw(float deltaTime);
    void PostDraw(float deltaTime);

    void ResetGPSDesc();
    
public:
    FORCEINLINE D3D12_GRAPHICS_PIPELINE_STATE_DESC& GetGPSDesc() { return gpsDesc;} ;

public:
    //绑定输入布局
    void BindInputLayout(const D3D12_INPUT_ELEMENT_DESC* inInputElementDescs, UINT inSize);

    //绑定根签名
    void BindRootSignature(ID3D12RootSignature* inRootSignature);

    //绑定顶点着色器和像素着色器
    void BindShader(const FShader& inVertextShader, const FShader& inPixelShader);

    //构建参数
    void BuildParam();

    void Build(int inPSOType);
    
    //绘制时调用
    void ResetPSO(int inPSOType);
    
    //只提供不透明层使用
    void ResetPSO();

    ID3D12PipelineState* GetPSO() { return PSO[pipelineState].Get(); }
    
public:
    void SetFillMode(bool bWireframe);
    
    //设置RT
    void SetRenderTarget(int index, D3D12_RENDER_TARGET_BLEND_DESC& inRenderTargetBlendDesc);
    
    void SetRasterizerState(const CD3DX12_RASTERIZER_DESC& inRasterizerState);
    
    void SetDepthStencilState(const CD3DX12_DEPTH_STENCIL_DESC& inDepthStencilState);

    //储存当前设置位默认
    void SaveGPSDescAsDefault();
private:
    //按键捕获
    void CaptureKeyboardKeys();

private:
    unordered_map<int, ComPtr<ID3D12PipelineState>> PSO;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC gpsDesc;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC defaultGPSDesc;

    EPipelineState pipelineState = EPipelineState::GrayModel;
};