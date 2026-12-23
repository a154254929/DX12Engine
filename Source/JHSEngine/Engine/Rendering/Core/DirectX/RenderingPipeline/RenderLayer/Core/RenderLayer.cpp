#include "RenderLayer.h"
#include "../RenderLayerManager.h"
#include "../../Geometry/GeometryMap.h"
#include "../../PipelineState/DirectXPipelineState.h"
#include "../../../../../../Mesh/Core/Material/Material.h"
#include "../../../../../../Component/Mesh/Core/MeshComponent.h"
#include "../../../../../../Mesh/Core/ObjectTransformation.h"

FRenderLayer::FRenderLayer()
    : renderPriority(0)
{
}

void FRenderLayer::RegisterRenderLayer()
{
    FRenderLayerManager::renderLayers.push_back(this->shared_from_this());
}

void FRenderLayer::Init(FGeometryMap* inGeometryMap, FDirectXPipelineState* inDirectXPipelineState)
{
    geometryMap = inGeometryMap;
    directXPipelineState = inDirectXPipelineState;
}

void FRenderLayer::PreDraw(float deltaTime)
{
}

void FRenderLayer::Draw(float deltaTime)
{
    //UINT descriptorOffset = GetD3dDevice()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    
    DrawMesh(deltaTime);
}

void FRenderLayer::PostDraw(float deltaTime)
{
    //删除renderData弱指针
    vector< vector<std::weak_ptr<FRenderingData>>::const_iterator> removeRenderingData;
    
    for (vector<weak_ptr<FRenderingData>>::const_iterator iter = renderingDatas.begin(); iter != renderingDatas.end(); ++iter)
    {
        if (iter->expired())
        {
            removeRenderingData.push_back(iter);
        }
    }

    for (auto& iter : removeRenderingData)
    {
        renderingDatas.erase(iter);
    }
}

void FRenderLayer::DrawObject(
    float deltaTime
    , std::weak_ptr<FRenderingData>& inWeakRenderingData
    , ERenderingConditions inRenderingConditions
)
{
    if (inWeakRenderingData.expired())  //判断弱指针是否被释放
    {
        return;
    }
    
    if (std::shared_ptr<FRenderingData> renderingData = inWeakRenderingData.lock())
    {
        if (!renderingData->meshComp->IsVisible())
        {
            return;
        }
        auto GetRenderingConditions = [inRenderingConditions, renderingData]()->bool
        {
            switch (inRenderingConditions)
            {
            case RC_Shadow:
                return renderingData->meshComp->IsCastShadow();
                break;
            default:
                return true;
            }
        };
        
        if (GetRenderingConditions())
        {
            UINT meshOffset = geometryMap->meshConstantBufferView.GetConstantBufferByteSize();
            
            D3D12_VERTEX_BUFFER_VIEW vbv = geometryMap->geometrys[renderingData->geometryKey].GetVertexBufferView();
            D3D12_INDEX_BUFFER_VIEW ibv = geometryMap->geometrys[renderingData->geometryKey].GetIndexBufferView();
                
            //CD3DX12_GPU_DESCRIPTOR_HANDLE meshDesHandle = CD3DX12_GPU_DESCRIPTOR_HANDLE(geometryMap->descriptorHeap.GetHeap()->GetGPUDescriptorHandleForHeapStart());

            GetGraphicsCommandList()->IASetIndexBuffer(&ibv);
            //绑定渲染流水线是的输入槽,可以在输入装配阶段转入顶点数据
            GetGraphicsCommandList()->IASetVertexBuffers(
                0,//起始输入槽0-15
                1,
                &vbv
            );

            //定义要绘制哪种图元 点 线 面
            EMaterialDisplayStatusType displayStatusType = (*renderingData->meshComp->GetMaterials())[0]->GetMaterialDisplayStatusType();
            GetGraphicsCommandList()->IASetPrimitiveTopology(
                (D3D_PRIMITIVE_TOPOLOGY)displayStatusType
            );

            //模型起始地址偏移
            // meshDesHandle.Offset(renderingData.meshObjectIndex, descriptorOffset);
            // GetGraphicsCommandList()->SetGraphicsRootDescriptorTable(0, meshDesHandle);
                
            //拿到每一个对象相对首地址的便宜
            D3D12_GPU_VIRTUAL_ADDRESS virtualMeshAddress = geometryMap->meshConstantBufferView.GetBuffer()->GetGPUVirtualAddress();
            D3D12_GPU_VIRTUAL_ADDRESS vAddress = virtualMeshAddress + renderingData->meshObjectIndex * meshOffset;
            GetGraphicsCommandList()->SetGraphicsRootConstantBufferView(
                0,
                vAddress
            );

            //真正绘制
            GetGraphicsCommandList()->DrawIndexedInstanced(
                renderingData->indexSize,//顶点索引数量
                1,//绘制数量
                renderingData->indexOffsetPosition,//顶点缓冲区第一个被绘制的索引
                renderingData->vertexOffsetPosition,//GPU从索引缓冲区读取的第一个索引位置
                0//在从顶点缓冲区中读取每个实例数据之前天道到每个索引的值
            );
        }
    }
}

void FRenderLayer::FindObjDraw(float deltaTime, const CMeshComponent* inMeshComponent)
{
    for (auto& tmpRenderingData :renderingDatas)
    {
        if (!tmpRenderingData.expired())  //判断弱指针是否被释放
        {
            if (tmpRenderingData.lock()->meshComp == inMeshComponent)
            {
                DrawObject(deltaTime, tmpRenderingData);
                break;
            }
        }
    }
}

void FRenderLayer::BuildPSO()
{
    BuildShader();
    
    //构建PSO
    directXPipelineState->BuildParam();
    
    if (buildPSODelegate.IsBound())
    {
        buildPSODelegate.Execute(directXPipelineState->GetGPSDesc());
    }
}

void FRenderLayer::UpdateCalculations(float deltaTime, const FViewportInfo viewportInfo)
{

    int meshIndex = 0;
    for (auto& tmpWeakRenderingData :renderingDatas)
    { 
        if (tmpWeakRenderingData.expired())  //判断弱指针是否被释放
        {
            continue;
        }
        
        if (std::shared_ptr<FRenderingData> renderingData = tmpWeakRenderingData.lock())
        {
        
            {
                XMFLOAT3& position = renderingData->meshComp->GetPosition();
                fvector_3d scale = renderingData->meshComp->GetScale();

                XMFLOAT3 rightVector = renderingData->meshComp->GetRightVector();
                XMFLOAT3 upVector = renderingData->meshComp->GetUpVector();
                XMFLOAT3 forwardVector = renderingData->meshComp->GetForwardVector();

                renderingData->worldMatrix = {
                    rightVector.x * scale.x,      rightVector.y * scale.y,      rightVector.z * scale.z,      0.f,
                    upVector.x * scale.x,         upVector.y * scale.y,         upVector.z * scale.z,         0.f,
                    forwardVector.x * scale.x,    forwardVector.y * scale.y,    forwardVector.z * scale.z,    0.f,
                    position.x,                   position.y,                   position.z,                   1.f
                };
            }
            //更新模型位置
            XMMATRIX artixWorld = XMLoadFloat4x4(&renderingData->worldMatrix);
            XMMATRIX artixTextureTransfom = XMLoadFloat4x4(&renderingData->textureTransform);
            FObjectTransformation objectTransformation;
            XMStoreFloat4x4(&objectTransformation.world, XMMatrixTranspose(artixWorld));
            XMStoreFloat4x4(&objectTransformation.textureTransformation, XMMatrixTranspose(artixTextureTransfom));
            
            XMVECTOR atrixWorldDeterminant = XMMatrixDeterminant(artixWorld);
            XMStoreFloat4x4(&objectTransformation.normalWorldMatrix, XMMatrixInverse(&atrixWorldDeterminant, artixWorld));
            
            //收集材质Index
            if (auto &inMat = (*renderingData->meshComp->GetMaterials())[0])
            {
                objectTransformation.materialIndex = inMat->GetMaterialIndex();
            }
            
            geometryMap->meshConstantBufferView.Update(renderingData->meshObjectIndex, &objectTransformation);
            meshIndex++;
            
        }
    }
}

void FRenderLayer::ResetPSO()
{
}

void FRenderLayer::ResetPSO(EPipelineState inPipelineState)
{
}

void FRenderLayer::DrawMesh(float deltaTime, ERenderingConditions inRenderingConditions)
{
    for (auto& renderingData : renderingDatas)
    {
        DrawObject(deltaTime, renderingData, inRenderingConditions);
    }
}

std::wstring FRenderLayer::BuildShadersPaths(const std::wstring& inShadersHLSLName)
{
    return FEnginePathHelper::GetEngineRelativeShadersPath() + L"\\" + inShadersHLSLName + L".hlsl";
}

void FRenderLayer::Add(std::weak_ptr<FRenderingData> inWeakRenderingData)
{
    renderingDatas.push_back(inWeakRenderingData);
}

void FRenderLayer::Remove(std::weak_ptr<FRenderingData> inWeakRenderingData)
{
    for (auto iter = renderingDatas.begin(); iter != renderingDatas.end(); ++iter)
    {
        if (iter->expired())
        {
            continue;
        }
        if (iter->lock() == inWeakRenderingData.lock())
        {
            renderingDatas.erase(iter);
            break;
        }
    }
}

void FRenderLayer::Clear()
{
    renderingDatas.clear();
}

void FRenderLayer::BuildShaderMacro(std::vector<ShaderType::FShaderMacro>& intShaderMacro)
{
    {
        ShaderType::FShaderMacro shaderMacro;
        char textureNumBuff[10] = {0};
        shaderMacro.Name = "Texture2DMap_Count";
        shaderMacro.Definition = _itoa(geometryMap->GetDrawTexture2DResourcesNumber(), textureNumBuff, 10);
        intShaderMacro.push_back(shaderMacro);
    }
    {
        ShaderType::FShaderMacro shaderMacro;
        char textureNumBuff[10] = {0};
        shaderMacro.Name = "Texture2DMap_Count";
        shaderMacro.Definition = _itoa(geometryMap->GetDrawTexture2DResourcesNumber(), textureNumBuff, 10);
        intShaderMacro.push_back(shaderMacro);
    }
    {
        ShaderType::FShaderMacro shaderMacro;
        char textureNumBuff[10] = {0};
        shaderMacro.Name = "CUBE_MAP_NUM";
        shaderMacro.Definition = _itoa(geometryMap->GetDrawTextureCubemapResourcesNumber(), textureNumBuff, 10);
        intShaderMacro.push_back(shaderMacro);
    }
    {
        ShaderType::FShaderMacro shaderMacro;
        shaderMacro.Name = "FOG_ON";
        shaderMacro.Definition =geometryMap->IsFogOn() ? "1" : "0";
        intShaderMacro.push_back(shaderMacro);
    }
}
