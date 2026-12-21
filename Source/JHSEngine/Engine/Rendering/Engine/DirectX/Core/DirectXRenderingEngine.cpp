#include "DirectXRenderingEngine.h"

#include "../../../../Debug/EngineDebug.h"
#include "../../../../Config/EngineRenderConfig.h"
#include "../../../../Rendering/Core/Rendering.h"
#include "../../../../Mesh/BoxMesh.h"
#include "../../../../Mesh/SphereMesh.h"
#include "../../../../Mesh/CylinderMesh.h"
#include "../../../../Mesh/ConeMesh.h"
#include "../../../../Mesh/PlaneMesh.h"
#include "../../../../Mesh/CustomMesh.h"
#include "../../../../Core/CoreObject/CoreMinimalObject.h"
#include "../../../../Mesh/Core/MeshManager.h"
#include "../../../../Mesh/Core/Material/Material.h"
#include "../../../../Core/World.h"
#include "../../../../Component/Mesh/Core/MeshComponent.h"
#include "../../../../Manager/LightManager.h"
#include "../../../../Actor/Light/ParallelLight.h"
#include "../../../../Actor/Light/PointLight.h"
#include "../../../../Actor/Light/SpotLight.h"
#include "../../../../Actor/Sky/Fog.h"

#if defined(_WIN32)
#include "../../../../Actor/Sky/Sky.h"
#include "../../../../Core/WinMainCommandParameters.h"
#include "../../../../Mesh/AesmaMesh.h"
#include "../../../../Mesh/DonutMesh.h"
#include "Engine/Core/Camera.h"


//class FVector
//{
//    unsigned char r;//255 ->[0,1]
//    unsigned char g;//255
//    unsigned char b;//255
//    unsigned char a;//255
//};

class GSky;

CDirectXRenderingEngine::CDirectXRenderingEngine()
    : currentFenceIndex(0)
    , m4xQualityLevels(0)
    , bMSAA4XEnabled(false)
    , backBufferFormat(DXGI_FORMAT::DXGI_FORMAT_R8G8B8A8_UNORM)
    , depthStencilBufferFormat(DXGI_FORMAT::DXGI_FORMAT_D24_UNORM_S8_UINT)
    , currentSwapBuffIndex(0)
{
    for (int i = 0; i < FEngineRenderConfig::GetRenderConfig()->SwapChainCount; ++i)
    {
        swapChainBuffer.push_back(ComPtr<ID3D12Resource>());
    }
    bTick = false;

    FCreateObjectParam param;
    param.owner = this;
    meshManager = CreateObject<CMeshManager>(param, new CMeshManager());
    lightManager = CreateObject<CLightManager>(param, new CLightManager());
}

CDirectXRenderingEngine::~CDirectXRenderingEngine()
{
    delete lightManager;
    delete meshManager;
}

int CDirectXRenderingEngine::PreInit(FWinMainCommandParameters inParameters)
{
    Engine_Log("DirectXRenderingEngine pre initialization complete.");
    return 0;
}

int CDirectXRenderingEngine::Init(FWinMainCommandParameters inParameters)
{
    InitDirect3D();

    PostInitDirect3D();

    meshManager->Init();

    Engine_Log("DirectXRenderingEngine initialization complete.");
    return 0;
}

#if EDITOR_ENGINE
#include "EditorEngine/SelectEditor/OperationHandle/MoveArrow.h"
#include "EditorEngine/SelectEditor/OperationHandle/RotateArrow.h"
#include "EditorEngine/SelectEditor/OperationHandle/ScaleArrow.h"
extern GMoveArrow* moveArrow;
extern GRotateArrow* rotateArrow;
extern GScaleArrow* scaleArrow;
#endif
int CDirectXRenderingEngine::PostInit()
{
    ANALYSIS_HRESULT(graphicsCommandList->Reset(commandAllocator.Get(), NULL));
    {
#if EDITOR_ENGINE
        if (GMoveArrow* editorMoveArrow = world->CreateActorObject<GMoveArrow>())
        {
            editorMoveArrow->CreateMesh();
            editorMoveArrow->SetPosition(XMFLOAT3(0.f, 0.f, 0.f));
            editorMoveArrow->SetScale(fvector_3d(1.f, 1.f, 1.f));
    
            moveArrow = editorMoveArrow;
        }
        
        if (GRotateArrow* editorRotateArrow = world->CreateActorObject<GRotateArrow>())
        {
            editorRotateArrow->CreateMesh();
            editorRotateArrow->SetPosition(XMFLOAT3(0.f, 0.f, 0.f));
            editorRotateArrow->SetScale(fvector_3d(1.f, 1.f, 1.f));
    
            rotateArrow = editorRotateArrow;
        }
        
        if (GScaleArrow* editorScaleArrow = world->CreateActorObject<GScaleArrow>())
        {
            editorScaleArrow->CreateMesh();
            editorScaleArrow->SetPosition(XMFLOAT3(0.f, 0.f, 0.f));
            editorScaleArrow->SetScale(fvector_3d(1.f, 1.f, 1.f));
    
            scaleArrow = editorScaleArrow;
        }
        
#endif
        //构建灯光
        if (GParallelLight* parallelLight1 = world->CreateActorObject<GParallelLight>())
        {
            parallelLight1->SetPosition(XMFLOAT3(0.0f, .0f, -8.0f));
            parallelLight1->SetRotation(fvector_3d(30.f, 45.0f, .0f));
            //parallelLight1->SetRotation(fvector_3d(00.f, 0.0f, .0f));
        }
        /*
        if (GParallelLight* parallelLight2 = world->CreateActorObject<GParallelLight>())
        {
            parallelLight2->SetPosition(XMFLOAT3(0.0f, 2.0f, -8.0f));
            parallelLight2->SetRotation(fvector_3d(45.f, -30.0f, .0f));
        }
        if (GPointLight* pointLight1 = world->CreateActorObject<GPointLight>())
        {
            pointLight1->SetPosition(XMFLOAT3(0.0f, .0f, 6.0f));
            pointLight1->SetRotation(fvector_3d(0.f, 0.0f, .0f));
            
            pointLight1->SetLightIntensity(fvector_3d(2.f, 2.f, 2.f));
            //spotLight1->SetStartAttenuation(1.f);
            pointLight1->SetEndAttenuation(10.f);
        }
        if (GSpotLight* spotLight1 = world->CreateActorObject<GSpotLight>())
        {
            spotLight1->SetPosition(XMFLOAT3(0.0f, 5.0f, -6.0f));
            spotLight1->SetRotation(fvector_3d(-15.f, 180.0f, .0f));
            
            spotLight1->SetLightIntensity(fvector_3d(1.3f, 1.3f, 1.3f));
            //spotLight1->SetStartAttenuation(1.f);
            spotLight1->SetEndAttenuation(130.f);
            spotLight1->SetConicalInnerCorner(45.f);
            spotLight1->SetConicalOuterCorner(60.f);
        }
        */
        
        if (GPlaneMesh* shadowPlaneMesh = world->CreateActorObject<GPlaneMesh>())
        {
            shadowPlaneMesh->CreateMesh(2, 2, 10, 10);
            
            shadowPlaneMesh->SetPosition(XMFLOAT3(5.0f, 5.f, 5.0f));
            shadowPlaneMesh->SetScale(fvector_3d(1.0f, 1.0f, 1.0f));
            shadowPlaneMesh->SetRotation(fvector_3d(180.0f, 0.0f, 90.0f));
            if (CMaterial* material = (*shadowPlaneMesh->GetMaterials())[0])
            {
                material->SetMaterialType(EMaterialType::ShadowMap);
            }
        }
        
        
        //构建Mesh
        //CMesh* boxMesh = meshManager->CreateBoxMesh(3, 2, 4);
        if (GPlaneMesh* planeMesh = world->CreateActorObject<GPlaneMesh>())
        {
            planeMesh->CreateMesh(10, 10, 10, 10);
            
            planeMesh->SetPosition(XMFLOAT3(.0f, -2.0f, .0f));
            planeMesh->SetScale(fvector_3d(6.0f, 6.0f, 6.0f));
            if (CMaterial* material = (*planeMesh->GetMaterials())[0])
            {
                material->SetBaseColor(fvector_4d(.5f, .8f, .5f, 1.f));
                material->SetMaterialType(EMaterialType::HalfLambertain);
            }
            planeMesh->SetPickup(false);
        }
        
        if (GSky* sky = world->CreateActorObject<GSky>())
        {
            sky->SetPosition(XMFLOAT3(0, 0, 0));
        }
        
        /*
        if (GFog* fog = world->CreateActorObject<GFog>())
        {
            fog->SetFogColor(fvector_color(0.6f, 0.6f, 0.6f, 1.0f));
            fog->SetFogStart(10.0f);
            fog->SetFogRange(101.f);
            fog->SetFogHeight(500.f);
            fog->SetFogTransparentCoefficient(0.05f);
        }
        */
        
        if (GDonutMesh* donutMesh = world->CreateActorObject<GDonutMesh>())
        {
            donutMesh->CreateMesh(3, 1, 20, 20);
            
            donutMesh->SetPosition(XMFLOAT3(0, 3.5, 4));
            if (CMaterial* material = (*donutMesh->GetMaterials())[0])
            {
                material->SetBaseColor(fvector_4d(1.f, 1.f, 1.f, 1.f));
                material->SetBaseColorIndexKey("Texture2.dds");
                material->SetMaterialType(EMaterialType::BaseColor);
            }
        }
        
        /*
        if (GAesmaMesh* aesmaMesh = world->CreateActorObject<GAesmaMesh>())
        {
            aesmaMesh->CreateMesh(3, 1, 3, 20, 20);
            
            aesmaMesh->SetPosition(XMFLOAT3(0, 3.5, 4));
            if (CMaterial* material = (*aesmaMesh->GetMaterials())[0])
            {
                material->SetBaseColor(fvector_4d(1.f, 1.f, 1.f, 1.f));
                material->SetBaseColorIndexKey(FEnginePathHelper::GetEngineRelativeContentPath() + "/Texture/Texture2.dds");
                material->SetMaterialType(EMaterialType::BaseColor);
            }
        }
        */
        
        /*
        string fbxPath = FEnginePathHelper::GetEngineRelativeContentPath() + "/Pet_Huqiu.fbx";
        if (GCustomMesh* fbxMesh = world->CreateActorObject<GCustomMesh>())
        {
            fbxMesh->CreateMesh(fbxPath);
            
            fbxMesh->SetPosition(XMFLOAT3(5, 3.5, 4));
            //fbxMesh->SetRotation(fvector_3d(90.f, 0.f, 0.f));
            fbxMesh->SetScale(fvector_3d(.01f, .01f, .01f));
            //fbxMesh->SetCastShadows(false);
            if (CMaterial* material = (*fbxMesh->GetMaterials())[0])
            {
                material->SetBaseColor(fvector_4d(1.f, 1.f, 1.f, 1.f));
                material->SetMaterialType(EMaterialType::HalfLambertain);
                material->SetFresnelF0(fvector_3d(1.f));
            }
        }
        */
        //GMesh* aesmaMesh = meshManager->CreateAesmaMesh(3, 1, 10, 20, 3);
        //GMesh* donutMesh = meshManager->CreateDonutMesh(3, .5f, 10, 10);
        
        if (GBoxMesh* boxMesh = world->CreateActorObject<GBoxMesh>())
        {
            boxMesh->CreateMesh(1, 1, 1);
            
            boxMesh->SetPosition(XMFLOAT3(0, 3.5, 4));
            if (CMaterial* material = (*boxMesh->GetMaterials())[0])
            {
                material->SetBaseColor(fvector_4d(1.f, 1.f, 1.f, 1.f));
                material->SetBaseColorIndexKey(FEnginePathHelper::GetEngineRelativeContentPath() + "/Texture/Texture2.dds");
                material->SetMaterialType(EMaterialType::BaseColor);
                material->SetFresnelF0(fvector_3d(1.f));
            }
        }

        if (GSphereMesh* sphereMeshLambertain = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshLambertain->CreateMesh(1, 20, 20);
            sphereMeshLambertain->SetPosition(XMFLOAT3(-4, 1, 4));
            {
                if (CMaterial* material = (*sphereMeshLambertain->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.5f, .5f, .8f, 1.f));
                    material->SetBaseColorIndexKey(FEnginePathHelper::GetEngineRelativeContentPath() + "/Texture/Texture2.dds");
                    material->SetNormalMapIndexKey(FEnginePathHelper::GetEngineRelativeContentPath() + "/Texture/Texture2_NRM.dds");
                    material->SetMaterialType(EMaterialType::BlinnPhong);
                }
            }
        }

        if (GSphereMesh* sphereMeshLambertain = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshLambertain->CreateMesh(1, 20, 20);
            sphereMeshLambertain->SetPosition(XMFLOAT3(-1.5, 1, 4));
            {
                if (CMaterial* material = (*sphereMeshLambertain->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.5f, .5f, .8f, 1.f));
                    material->SetBaseColorIndexKey("Texture2.dds");
                    material->SetSpecularMapIndexKey("Texture2_SPEC.dds");
                    material->SetMaterialType(EMaterialType::BlinnPhong);
                }
            }
        }

        if (GSphereMesh* sphereMeshLambertain = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshLambertain->SetRenderLayerType(EMeshRenderLayerType::RENDERLAYER_OPAQUE_REFLECTOR);
            sphereMeshLambertain->CreateMesh(1, 20, 20);
            sphereMeshLambertain->SetPosition(XMFLOAT3(1.5, 1, 4));
            {
                if (CMaterial* material = (*sphereMeshLambertain->GetMaterials())[0])
                {
                    //material->SetDynamicReflection(true);
                    material->SetBaseColor(fvector_4d(.5f, .5f, .8f, 1.f));
                    material->SetBaseColorIndexKey("Texture'/Project/Texture/Texture1.Texture1.dds'");
                    material->SetMaterialType(EMaterialType::BlinnPhong);
                }
            }
        }

        if (GSphereMesh* sphereMeshLambertain = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshLambertain->CreateMesh(1, 20, 20);
            sphereMeshLambertain->SetPosition(XMFLOAT3(4.5, 1, 4));
            {
                if (CMaterial* material = (*sphereMeshLambertain->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.5f, .5f, .8f, 1.f));
                    material->SetBaseColorIndexKey("Texture'/Project/Texture/Texture1.Texture1.dds'");
                    material->SetNormalMapIndexKey("Texture'/Project/Texture/Texture1_NRM.Texture1_NRM.dds'");
                    material->SetMaterialType(EMaterialType::BlinnPhong);
                }
            }
        }
        /////////////////////////////////////////////

        if (GSphereMesh* sphereMeshLambertain = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshLambertain->CreateMesh(1, 20, 20);
            sphereMeshLambertain->SetPosition(XMFLOAT3(-4, 1, 0));
            {
                if (CMaterial* material = (*sphereMeshLambertain->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.5f, .5f, .8f, 1.f));
                    material->SetMaterialType(EMaterialType::Lambertain);
                }
            }
        }
        

        if (GSphereMesh* sphereMeshHalfLambertain = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshHalfLambertain->CreateMesh(1, 20, 20);
            sphereMeshHalfLambertain->SetPosition(XMFLOAT3(-1.5, 1, 0));
            {
                if (CMaterial* material = (*sphereMeshHalfLambertain->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.8f, .5f, .5f, 1.f));
                    material->SetMaterialType(EMaterialType::HalfLambertain);
                }
            }
        }

        if (GSphereMesh* sphereMeshPhong = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshPhong->CreateMesh(1, 20, 20);
            sphereMeshPhong->SetPosition(XMFLOAT3(1.5, 1, 0));
            {
                if (CMaterial* material = (*sphereMeshPhong->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.8f, .5f, .5f, 1.f));
                    material->SetRoughness(.8f);
                    material->SetMaterialType(EMaterialType::Phong);
                }
            }
        }

        if (GSphereMesh* sphereMeshBlinPhong = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshBlinPhong->CreateMesh(1, 20, 20);
            sphereMeshBlinPhong->SetPosition(XMFLOAT3(4, 1, 0));
            {
                if (CMaterial* material = (*sphereMeshBlinPhong->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.8f, .5f, .5f, 1.f));
                    material->SetRoughness(.1f);
                    material->SetFresnelF0(fvector_3d(.1f));
                    material->SetMaterialType(EMaterialType::BlinnPhong);
                }
            }
        }

        /////////////////////////////////////////////

        if (GSphereMesh* sphereMeshHalfLambertain = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshHalfLambertain->CreateMesh(1, 20, 20);
            sphereMeshHalfLambertain->SetPosition(XMFLOAT3(-4, 3.5, 0));
            {
                if (CMaterial* material = (*sphereMeshHalfLambertain->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.8f, .5f, .5f, 1.f));
                    material->SetMaterialType(EMaterialType::Wrap);
                }
            }
        }

        if (GSphereMesh* sphereMeshLambertain = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshLambertain->CreateMesh(1, 20, 20);
            sphereMeshLambertain->SetPosition(XMFLOAT3(-1.5, 3.5f, 0));
            {
                if (CMaterial* material = (*sphereMeshLambertain->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.5f, .5f, .8f, 1.f));
                    material->SetMaterialType(EMaterialType::Fresnel);
                }
            }
        }

        if (GSphereMesh* sphereMeshBlinPhong = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshBlinPhong->CreateMesh(1, 20, 20);
            sphereMeshBlinPhong->SetPosition(XMFLOAT3(1.5, 3.5, 0));
            {
                if (CMaterial* material = (*sphereMeshBlinPhong->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.8f, .5f, .5f, 1.f));
                    material->SetRoughness(.95f);
                    material->SetMaterialType(EMaterialType::Minnaaer);
                }
            }
        }
        if (GSphereMesh* sphereMeshBanded = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshBanded->CreateMesh(1, 20, 20);
            sphereMeshBanded->SetPosition(XMFLOAT3(4, 3.5, 0));
            {
                if (CMaterial* material = (*sphereMeshBanded->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.8f, .5f, .5f, 1.f));
                    material->SetRoughness(.95f);
                    material->SetMaterialType(EMaterialType::Banded);
                }
            }
        }

        ////////////////////////////////////////////////////////////////

        if (GSphereMesh* sphereMeshBanded1 = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshBanded1->CreateMesh(1, 20, 20);
            sphereMeshBanded1->SetPosition(XMFLOAT3(4.f, 6.f, 0));
            {
                if (CMaterial* material = (*sphereMeshBanded1->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.8f, .5f, .5f, 1.f));
                    material->SetRoughness(.95f);
                    material->SetMaterialType(EMaterialType::Banded1);
                }
            }
        }

        if (GSphereMesh* sphereMeshAnisotropyKajiyaKay = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshAnisotropyKajiyaKay->CreateMesh(1, 20, 20);
            sphereMeshAnisotropyKajiyaKay->SetPosition(XMFLOAT3(1.5f, 6.f, 0));
            {
                if (CMaterial* material = (*sphereMeshAnisotropyKajiyaKay->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.8f, .5f, .5f, 1.f));
                    material->SetRoughness(.95f);
                    material->SetMaterialType(EMaterialType::AnisotropyKajiyaKay);
                }
            }
        }

        if (GSphereMesh* sphereMeshBanded2 = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshBanded2->CreateMesh(1, 20, 20);
            sphereMeshBanded2->SetPosition(XMFLOAT3(-1.5f, 6.f, 0));
            {
                if (CMaterial* material = (*sphereMeshBanded2->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.8f, .5f, .5f, 1.f));
                    material->SetRoughness(.95f);
                    material->SetMaterialType(EMaterialType::Banded2);
                }
            }
        }

        if (GSphereMesh* sphereMeshBack = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshBack->CreateMesh(1, 20, 20);
            sphereMeshBack->SetPosition(XMFLOAT3(-4.f, 6.f, 0));
            {
                if (CMaterial* material = (*sphereMeshBack->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.2f, .7f, .2f, 1.f));
                    material->SetRoughness(.95f);
                    material->SetMaterialType(EMaterialType::Back);
                }
            }
        }

        ////////////////////////////////////////////////////////

        if (GSphereMesh* sphereMeshOrenNayar = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshOrenNayar->CreateMesh(1, 20, 20);
            sphereMeshOrenNayar->SetPosition(XMFLOAT3(-4.f, 8.5f, 0));
            {
                if (CMaterial* material = (*sphereMeshOrenNayar->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.2f, .7f, .2f, 1.f));
                    material->SetRoughness(.7f);
                    material->SetMaterialType(EMaterialType::OrenNayar);
                }
            }
        }

        /*if (GMesh* cylinderMesh = meshManager->CreateCylinderMesh(1, 5, 10, 20, 3))
        {
            cylinderMesh->SetRotation(fvector_3d(-90, 0, 0));
        }

        if (GMesh* coneMesh = meshManager->CreateConeMesh(1, 5, 20, 5))
        {
            coneMesh->SetScale(fvector_3d(0.1f, 1.f, 1.f));
        }
        */
        /*
        string objPath = "../JHSEngine/Rock.obj";
        string objPath = "../JHSEngine/ball.obj";
        GMesh* customMesh = meshManager->CreateMesh(objPath);
        */
        //GMesh* aesmaMesh = meshManager->CreateAesmaMesh(3, 1, 10, 20, 3);
        //GMesh* donutMesh = meshManager->CreateDonutMesh(3, .5f, 10, 10);

        if (GSphereMesh* sphereMeshPBR = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshPBR->CreateMesh(1, 20, 20);
            sphereMeshPBR->SetPosition(XMFLOAT3(-1.5f, 8.5f, 0));
            {
                if (CMaterial* material = (*sphereMeshPBR->GetMaterials())[0])
                {
                    material->SetBaseColor(fvector_4d(.9f, .9f, .9f, 1.f));
                    material->SetRoughness(.7f);
                    material->SetMaterialType(EMaterialType::PBR);
                }
            }
        }

        //线框显示
        if (GSphereMesh* sphereMeshWireframeDisplay = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshWireframeDisplay->CreateMesh(1, 20, 20);
            sphereMeshWireframeDisplay->SetPosition(XMFLOAT3(1.5f, 8.5f, 0));
            {
                if (CMaterial* material = (*sphereMeshWireframeDisplay->GetMaterials())[0])
                {
                    material->SetMaterialDisplayStatusType(EMaterialDisplayStatusType::WireframeDisplay);
                }
            }
        }

        //点状显示
        if (GSphereMesh* sphereMeshPointDisplay = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshPointDisplay->CreateMesh(1, 20, 20);
            sphereMeshPointDisplay->SetPosition(XMFLOAT3(4.f, 8.5f, 0));
            {
                if (CMaterial* material = (*sphereMeshPointDisplay->GetMaterials())[0])
                {
                    material->SetMaterialDisplayStatusType(EMaterialDisplayStatusType::PointDisplay);
                }
            }
        }

        ////////////////////////////////////////////////////////

        //BaseColor
        if (GSphereMesh* sphereMeshBaseColor = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshBaseColor->CreateMesh(1, 20, 20);
            sphereMeshBaseColor->SetPosition(XMFLOAT3(-4.f, 11.0f, 0));
            {
                if (CMaterial* material = (*sphereMeshBaseColor->GetMaterials())[0])
                {
                    material->SetMaterialDisplayStatusType(EMaterialDisplayStatusType::WireframeDisplay);
                    material->SetMaterialType(EMaterialType::BaseColor);
                }
            }
        }
        
        //法线
        if (GSphereMesh* sphereMeshNormal = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshNormal->CreateMesh(1, 20, 20);
            sphereMeshNormal->SetPosition(XMFLOAT3(-1.5f, 11.0f, 0));
            {
                if (CMaterial* material = (*sphereMeshNormal->GetMaterials())[0])
                {
                    material->SetMaterialType(EMaterialType::Normal);
                }
            }
        }
        
        //世界法线
        if (GSphereMesh* sphereMeshWorldNormal = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshWorldNormal->CreateMesh(1, 20, 20);
            sphereMeshWorldNormal->SetPosition(XMFLOAT3(1.5f, 11.0f, 0));
            {
                if (CMaterial* material = (*sphereMeshWorldNormal->GetMaterials())[0])
                {
                    material->SetMaterialType(EMaterialType::WorldNormal);
                }
            }
        }
        
        if (GSphereMesh* sphereMeshTransparent = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshTransparent->SetRenderLayerType(EMeshRenderLayerType::RENDERLAYER_TRANSPARENT);
            
            sphereMeshTransparent->CreateMesh(1, 20, 20);
            sphereMeshTransparent->SetPosition(XMFLOAT3(4.5f, 11.0f, 0));
            {
                if (CMaterial* material = (*sphereMeshTransparent->GetMaterials())[0])
                {
                    material->SetBaseColorIndexKey("Noise_RGBA_1024.dds");
                    material->SetMaterialType(EMaterialType::BaseColor);
                }
            }
        }

        ////////////////////////////////////////////////////////
        
        //反射球
        if (GSphereMesh* sphereMeshReflectionCubemap = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshReflectionCubemap->SetRenderLayerType(EMeshRenderLayerType::RENDERLAYER_OPAQUE_REFLECTOR);
            sphereMeshReflectionCubemap->CreateMesh(1, 20, 20);
            sphereMeshReflectionCubemap->SetPosition(XMFLOAT3(4.5f, 13.5f, 0));
            {
                if (CMaterial* material = (*sphereMeshReflectionCubemap->GetMaterials())[0])
                {
                    //material->SetDynamicReflection(true);
                    material->SetBaseColor(fvector_4d(1.f));
                    material->SetMaterialType(EMaterialType::BlinnPhong);
                    material->SetRoughness(0.11);
                    material->SetFresnelF0(0.8f);
                }
            }
        }
        
        //反射球-折射
        if (GSphereMesh* sphereMeshRefraction = world->CreateActorObject<GSphereMesh>())
        {
            sphereMeshRefraction->SetRenderLayerType(EMeshRenderLayerType::RENDERLAYER_OPAQUE_REFLECTOR);
            sphereMeshRefraction->CreateMesh(1, 20, 20);
            sphereMeshRefraction->SetPosition(XMFLOAT3(1.5f, 13.5f, 0));
            {
                if (CMaterial* material = (*sphereMeshRefraction->GetMaterials())[0])
                {
                    material->SetDynamicReflection(true);
                    material->SetBaseColor(fvector_4d(1.f));
                    material->SetMaterialType(EMaterialType::Refraction);
                    material->SetRoughness(0.11);
                    material->SetFresnelF0(0.8f);
                }
            }
        }
    }
    meshManager->BuildMesh();

    ANALYSIS_HRESULT(graphicsCommandList->Close());

    ID3D12CommandList* commandList[] = { graphicsCommandList.Get() };
    commandQueue->ExecuteCommandLists(_countof(commandList), commandList);

    WaitGPUCommandQueueComplete();
    Engine_Log("Engine post initialization complete.");
    return 0;
}

void CDirectXRenderingEngine::UpdateCalculations(float deltaTime, const FViewportInfo viewportInfo)
{
    meshManager->UpdateCalculations(deltaTime, viewportInfo);
}

void CDirectXRenderingEngine::Tick(float deltaTime)
{
    //重置录制相关的内存,为下一帧做准备
    ANALYSIS_HRESULT(commandAllocator->Reset());
    
    meshManager->PreDraw(deltaTime);

    StartSetMainViewportRenderTarget();

    //渲染其他内容
    meshManager->Draw(deltaTime);
    meshManager->PostDraw(deltaTime);
    
    EndSetMainViewportRenderTarget();

    //录入完成
    ANALYSIS_HRESULT(graphicsCommandList->Close());

    //提交命令
    ID3D12CommandList* commandList[] = { graphicsCommandList.Get() };
    commandQueue->ExecuteCommandLists(_countof(commandList), commandList);

    //交换两个buff缓冲区
    ANALYSIS_HRESULT(swapChain->Present(0, 0));
    currentSwapBuffIndex ^= 1;

    //CPU等待GPU
    WaitGPUCommandQueueComplete();
}

int CDirectXRenderingEngine::PreExit()
{
    Engine_Log("Engine pre exit complete.");
    return 0;
}

int CDirectXRenderingEngine::Exit()
{
    Engine_Log("Engine exit complete.");
    return 0;
}

int CDirectXRenderingEngine::PostExit()
{
    FEngineRenderConfig::Destroy();
    Engine_Log("Engine post exit complete.");
    return 0;
}

void CDirectXRenderingEngine::StartSetMainViewportRenderTarget()
{

    //指向那个资源 转换状态
    CD3DX12_RESOURCE_BARRIER resourceBarrierPresent = 
        CD3DX12_RESOURCE_BARRIER::Transition(
            GetCurrentSwapBuff(),
            D3D12_RESOURCE_STATE_PRESENT,
            D3D12_RESOURCE_STATE_RENDER_TARGET
        );

    graphicsCommandList->ResourceBarrier(1, &resourceBarrierPresent);

    
    //需要每帧执行,绑定矩形框
    graphicsCommandList->RSSetViewports(1, &world->GetCamera()->viewportInfo);
    graphicsCommandList->RSSetScissorRects(1, &world->GetCamera()->viewportRect);

    //输出的合并阶段
    D3D12_CPU_DESCRIPTOR_HANDLE swapBufferView = GetCurrentSwapBufferView();
    D3D12_CPU_DESCRIPTOR_HANDLE depthStencilView = GetCurrentDepthStencilView();
    graphicsCommandList->OMSetRenderTargets(
        1,
        &swapBufferView,
        true,
        &depthStencilView
    );
}

void CDirectXRenderingEngine::EndSetMainViewportRenderTarget()
{
    //指向那个资源 转换其状态
    CD3DX12_RESOURCE_BARRIER resourceBarrierPresentRenderTarget = CD3DX12_RESOURCE_BARRIER::Transition(
        GetCurrentSwapBuff(),
        D3D12_RESOURCE_STATE_RENDER_TARGET,
        D3D12_RESOURCE_STATE_PRESENT
    );
    graphicsCommandList->ResourceBarrier(1, &resourceBarrierPresentRenderTarget);
}

void CDirectXRenderingEngine::ClearMainViewportSwapChainCanvas()
{
    //清除画布
    graphicsCommandList->ClearRenderTargetView(
        GetCurrentSwapBufferView(),
        DirectX::Colors::CadetBlue,
        0,
        nullptr
    );

    //清除深度模板缓存
    graphicsCommandList->ClearDepthStencilView(
        GetCurrentDepthStencilView(),
        D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL,
        1.f,
        0,
        0,
        NULL
    );
}

ID3D12Resource* CDirectXRenderingEngine::GetCurrentSwapBuff() const
{
    return swapChainBuffer[currentSwapBuffIndex].Get();
}

D3D12_CPU_DESCRIPTOR_HANDLE CDirectXRenderingEngine::GetCurrentSwapBufferView() const
{
    return CD3DX12_CPU_DESCRIPTOR_HANDLE(
        rtvHeap->GetCPUDescriptorHandleForHeapStart(),
        currentSwapBuffIndex,
        rtvDescriptorSize
    );
}

D3D12_CPU_DESCRIPTOR_HANDLE CDirectXRenderingEngine::GetCurrentDepthStencilView() const
{
    return dsvHeap->GetCPUDescriptorHandleForHeapStart();
}

UINT CDirectXRenderingEngine::GetDXGISampleCount() const
{
    return bMSAA4XEnabled ? 4 : 1;
}

UINT CDirectXRenderingEngine::GetDXGISampleQuality() const
{
    return bMSAA4XEnabled ? (m4xQualityLevels - 1) : 0;
}

void CDirectXRenderingEngine::WaitGPUCommandQueueComplete()
{
    currentFenceIndex++;

    //像GPU设置新的隔离点 等待GPU处理完信号
    ANALYSIS_HRESULT(commandQueue->Signal(fence.Get(), currentFenceIndex));

    if (fence->GetCompletedValue() < currentFenceIndex)
    {
        //创建或打开一个事件内核对象,并返回该对象的句柄
        //SECURITY_ATTRIBUTES
        //CREATE_EVENT_INITIAL_SET  0x00000002
        //CREATE_EVENT_MANUAL_RESET 0x00000001
        //ResetEvents
        HANDLE eventEX = CreateEventEx(NULL, NULL, 0, EVENT_ALL_ACCESS);

        //GPU完成后会通知句柄
        ANALYSIS_HRESULT(fence->SetEventOnCompletion(currentFenceIndex, eventEX));

        //等待GPU,阻塞主线程
        WaitForSingleObject(eventEX, INFINITE);
        CloseHandle(eventEX);
    }
}

bool CDirectXRenderingEngine::InitDirect3D()
{
    //Debug
    ComPtr<ID3D12Debug> d3d12Debug;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&d3d12Debug))))
    {
        d3d12Debug->EnableDebugLayer();
    }

    //HRESULT
    //  S_OK            
    //  E_UNEXCEPTED        意外失败
    //  E_NOTIMPL           未实现
    //  E_INVALIDARG        未能分配所需的内存
    //  E_NOINTERFACE       不支持此接口
    //  E_POINTER           无效指针
    //  E_HANDLE            无效句柄
    //  E_ABORT             操作终止
    ANALYSIS_HRESULT(CreateDXGIFactory1(IID_PPV_ARGS(&dxgiFactory)));
    HRESULT d3dDeviceResult = D3D12CreateDevice(NULL, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&d3dDevice));
    if (FAILED(d3dDeviceResult))
    {
        //warp
        ComPtr<IDXGIAdapter> warpAdapter;
        ANALYSIS_HRESULT(dxgiFactory->EnumWarpAdapter(IID_PPV_ARGS(&warpAdapter)));
        ANALYSIS_HRESULT(D3D12CreateDevice(warpAdapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&d3dDevice)));
    }

    //创建Fence对象,为CPU和GPU同步做准备
    //D3D12_FENCE_FLAG_NONE
    //D3D12_FENCE_FLAG_SHARED
    //D3D12_FENCE_FLAG_SHARED_CROSS_ADAPTER
    /*
    fence->SetEnventOnCompletion
    提交命令
    提交呈现
    Queue->Signal
    wait
    */
    ANALYSIS_HRESULT(d3dDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)));

    ////////////////////////////////////////////////////////////////////////////////////////
        //INT Priority 
        //D3D12_COMMAND_QUEUE_PRIORITY
        //D3D12_COMMAND_QUEUE_PRIORITY_NORMAL
        //D3D12_COMMAND_QUEUE_PRIORITY_HIGH
        //NodeMask Ö¸Ê¾¸ÃÃüÁî¶ÓÁÐÓ¦ÔÚÄÄ¸öGPU½ÚµãÉÏÖ´ÐÐ

        //初始化命令对象
    D3D12_COMMAND_QUEUE_DESC queueDesc = {};
    queueDesc.Type = D3D12_COMMAND_LIST_TYPE::D3D12_COMMAND_LIST_TYPE_DIRECT;
    queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAGS::D3D12_COMMAND_QUEUE_FLAG_NONE;
    ANALYSIS_HRESULT(d3dDevice->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&commandQueue)));

    ID3D12CommandAllocator Allocator();
    ANALYSIS_HRESULT(d3dDevice->CreateCommandAllocator(
        D3D12_COMMAND_LIST_TYPE::D3D12_COMMAND_LIST_TYPE_DIRECT,
        IID_PPV_ARGS(commandAllocator.GetAddressOf())
    ));

    ANALYSIS_HRESULT(d3dDevice->CreateCommandList(
        0,//默认一个GPU
        D3D12_COMMAND_LIST_TYPE::D3D12_COMMAND_LIST_TYPE_DIRECT,
        commandAllocator.Get(),//将CommandList关联到分配器
        NULL,//ID3D12PipelineState
        IID_PPV_ARGS(graphicsCommandList.GetAddressOf())
    ));

    ANALYSIS_HRESULT(graphicsCommandList->Close());
    //多重采样
    ////////////////////////////////////////////////////////////////////////////////
    D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS qualityLevels;
    qualityLevels.Format = backBufferFormat;
    qualityLevels.SampleCount = 4;
    qualityLevels.Flags = D3D12_MULTISAMPLE_QUALITY_LEVEL_FLAGS::D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_NONE;
    qualityLevels.NumQualityLevels = 0;

    ANALYSIS_HRESULT(d3dDevice->CheckFeatureSupport(
        D3D12_FEATURE::D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS,
        &qualityLevels,
        sizeof(qualityLevels)
    ));

    m4xQualityLevels = qualityLevels.NumQualityLevels;

    //交换链
////////////////////////////////////////////////////////////////////
    swapChain.Reset();
    DXGI_SWAP_CHAIN_DESC swapChainDesc;
    swapChainDesc.BufferDesc.Width = FEngineRenderConfig::GetRenderConfig()->ScreenWidth;
    swapChainDesc.BufferDesc.Height = FEngineRenderConfig::GetRenderConfig()->ScreenHeight;
    swapChainDesc.BufferDesc.RefreshRate.Numerator = FEngineRenderConfig::GetRenderConfig()->RefreshRate;
    swapChainDesc.BufferDesc.RefreshRate.Denominator = 1;
    swapChainDesc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER::DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
    swapChainDesc.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
    swapChainDesc.BufferDesc.Format = backBufferFormat;

    swapChainDesc.BufferCount = FEngineRenderConfig::GetRenderConfig()->SwapChainCount;
    //DXGI_USAGE_BACK_BUFFER //
    //DXGI_USAGE_READ_ONLY 
    //DXGI_USAGE_SHADER_INPUT
    //DXGI_USAGE_SHARED
    //DXGI_USAGE_UNORDERED_ACCESS
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;//使用表面或者资源作为输出渲染目标
    swapChainDesc.OutputWindow = mainWindowsHandle;//指定Window句柄
    swapChainDesc.Windowed = true;//以窗口运行
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT::DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapChainDesc.Flags = DXGI_SWAP_CHAIN_FLAG::DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

    swapChainDesc.SampleDesc.Count = GetDXGISampleCount();
    swapChainDesc.SampleDesc.Quality = GetDXGISampleQuality();

    ANALYSIS_HRESULT(dxgiFactory->CreateSwapChain(
        commandQueue.Get(),
        &swapChainDesc,
        swapChain.GetAddressOf()
    ));

    //资源描述对象
    ////////////////////////////////////////////////////////////////////////////////
    D3D12_DESCRIPTOR_HEAP_DESC rtvDescriptorHeapDesc;
    rtvDescriptorHeapDesc.NumDescriptors =
        FEngineRenderConfig::GetRenderConfig()->SwapChainCount //交换链
        + 6                                                    //实时cubemap
        + 6                                                    //ShadowCubemap
        + 1                                                    //NormalBuffer
        + 1;                                                   //AmbientBuffer
    /*
        D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV  CBV常量缓冲区视图 SRV着色器资源视图 UAV无需访问视图
        D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER      采样器视图
        D3D12_DESCRIPTOR_HEAP_TYPE_RTV          渲染目标视图
        D3D12_DESCRIPTOR_HEAP_TYPE_DSV          深度/蒙版视图资源
    */
    rtvDescriptorHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    rtvDescriptorHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    rtvDescriptorHeapDesc.NodeMask = 0;
    ANALYSIS_HRESULT(d3dDevice->CreateDescriptorHeap(&rtvDescriptorHeapDesc, IID_PPV_ARGS(rtvHeap.GetAddressOf())));

    D3D12_DESCRIPTOR_HEAP_DESC dsvDescriptorHeapDesc;
    dsvDescriptorHeapDesc.NumDescriptors = 1 + 1 + 1 + 1; //主视口+实时cubmap+shadowMap+ShadowCubemap
    dsvDescriptorHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    dsvDescriptorHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    dsvDescriptorHeapDesc.NodeMask = 0;
    ANALYSIS_HRESULT(d3dDevice->CreateDescriptorHeap(&dsvDescriptorHeapDesc, IID_PPV_ARGS(dsvHeap.GetAddressOf())));

    return false;
}

void CDirectXRenderingEngine::PostInitDirect3D()
{
    //同步
    WaitGPUCommandQueueComplete();

    ANALYSIS_HRESULT(graphicsCommandList->Reset(commandAllocator.Get(), NULL));
    for (int i = 0; i < FEngineRenderConfig::GetRenderConfig()->SwapChainCount; ++i)
    {
        swapChainBuffer[i].Reset();
    }
    depthStencilBuffer.Reset();

    swapChain->ResizeBuffers(
        FEngineRenderConfig::GetRenderConfig()->SwapChainCount,
        FEngineRenderConfig::GetRenderConfig()->ScreenWidth,
        FEngineRenderConfig::GetRenderConfig()->ScreenHeight,
        backBufferFormat,
        DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH
    );

    //拿到描述Size
    rtvDescriptorSize = d3dDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    CD3DX12_CPU_DESCRIPTOR_HANDLE heapHandle(rtvHeap->GetCPUDescriptorHandleForHeapStart());
    for (int i = 0; i < FEngineRenderConfig::GetRenderConfig()->SwapChainCount; ++i)
    {
        swapChain->GetBuffer(i, IID_PPV_ARGS(&swapChainBuffer[i]));
        d3dDevice->CreateRenderTargetView(
            swapChainBuffer[i].Get(),
            nullptr,
            heapHandle
        );
        heapHandle.Offset(1, rtvDescriptorSize);
    }

    D3D12_RESOURCE_DESC resourceDesc;
    resourceDesc.Width = FEngineRenderConfig::GetRenderConfig()->ScreenWidth;
    resourceDesc.Height = FEngineRenderConfig::GetRenderConfig()->ScreenHeight;
    resourceDesc.Alignment = 0;
    resourceDesc.MipLevels = 1;
    resourceDesc.DepthOrArraySize = 1;
    resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    resourceDesc.SampleDesc.Count = GetDXGISampleCount();
    resourceDesc.SampleDesc.Quality = GetDXGISampleQuality();
    resourceDesc.Format = DXGI_FORMAT_R24G8_TYPELESS;
    resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
    resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;

    D3D12_CLEAR_VALUE clearValue;
    clearValue.DepthStencil.Depth = 1.f;
    clearValue.DepthStencil.Stencil = 0;
    clearValue.Format = depthStencilBufferFormat;

    CD3DX12_HEAP_PROPERTIES heapProperties = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
    d3dDevice->CreateCommittedResource(
        &heapProperties,
        D3D12_HEAP_FLAG_NONE,
        &resourceDesc,
        D3D12_RESOURCE_STATE_COMMON,
        &clearValue,
        IID_PPV_ARGS(depthStencilBuffer.GetAddressOf())
    );

    D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc;
    dsvDesc.Format = depthStencilBufferFormat;
    dsvDesc.Texture2D.MipSlice = 0;
    dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
    dsvDesc.Flags = D3D12_DSV_FLAG_NONE;
    d3dDevice->CreateDepthStencilView(
        depthStencilBuffer.Get(),
        &dsvDesc,
        dsvHeap->GetCPUDescriptorHandleForHeapStart()
    );

    CD3DX12_RESOURCE_BARRIER resourceBarrier = CD3DX12_RESOURCE_BARRIER::Transition(
        depthStencilBuffer.Get(),
        D3D12_RESOURCE_STATE_COMMON,
        D3D12_RESOURCE_STATE_DEPTH_WRITE
    );
    graphicsCommandList->ResourceBarrier(1, &resourceBarrier);
    graphicsCommandList->Close();

    ID3D12CommandList* commandList[] = { graphicsCommandList.Get() };
    commandQueue->ExecuteCommandLists(_countof(commandList), commandList);

    WaitGPUCommandQueueComplete();
    return;
}
#endif
