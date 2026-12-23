#pragma once
#include "../../../../../../Interface/DirectXDeviceInterface.h"
#include "../../../../../../Shader/Core/Shader.h"
#include "../../Geometry/RenderingData.h"
#include "../../../../../../Shader/Core/ShaderType.h"
#include "../../RenderingPipelineType.h"

class FGeometryMap;
struct FDirectXPipelineState;
class FViewportInfo;

DEFINITION_SIMPLE_SINGLE_DELEGATE(FBuildPSODelegate, void, D3D12_GRAPHICS_PIPELINE_STATE_DESC&);

class FRenderLayer : public IDirectXDeviceInterface, public std::enable_shared_from_this<FRenderLayer>
{
    friend class FGeometry;
    friend class FGeometryMap;
    
public:
    FBuildPSODelegate buildPSODelegate;
    
public:
    FRenderLayer();
    
    void RegisterRenderLayer();
    
    //基础注册环境
    virtual void Init(FGeometryMap* inGeometryMap, FDirectXPipelineState* inDirectXPipelineState);

    virtual void PreDraw(float deltaTime);
    virtual void Draw(float deltaTime);
    virtual void PostDraw(float deltaTime);
    
    virtual void DrawObject(float deltaTime, std::weak_ptr<FRenderingData>& inWeakRenderingData, ERenderingConditions inRenderingConditions = ERenderingConditions::RC_None);
    virtual void FindObjDraw(float deltaTime, const CMeshComponent* inMeshComponent);
    
    virtual void BuildPSO();

    virtual void UpdateCalculations(float deltaTime, const FViewportInfo viewportInfo);

    //单独设置PSO
    virtual void ResetPSO();
    virtual void ResetPSO(EPipelineState inPipelineState);
    //渲染 不包含PSO
    virtual void DrawMesh(float deltaTime, ERenderingConditions inRenderingConditions = ERenderingConditions::RC_None);
    
public:
    std::wstring BuildShadersPaths(const std::wstring& inShadersHLSLName);
    
public:  
    const UINT GetRenderLayerPriority() const {return renderPriority;}
    
    void Add(std::weak_ptr<FRenderingData> inWeakRenderingData);
    void Remove(std::weak_ptr<FRenderingData> inWeakRenderingData);
    void Clear();
public:
    virtual void BuildShader(){};
    
    virtual void BuildShaderMacro(std::vector<ShaderType::FShaderMacro>& intShaderMacro);
    
    virtual int GetRenderLayerType() const = 0;
    

protected:
    UINT renderPriority;
protected:
    FShader vertexShader;
    FShader pixelShader;
    std::vector<D3D12_INPUT_ELEMENT_DESC> inputElementDesc;
    
    std::vector<std::weak_ptr<FRenderingData>> renderingDatas;
    
    FGeometryMap* geometryMap;
    FDirectXPipelineState* directXPipelineState;
};
