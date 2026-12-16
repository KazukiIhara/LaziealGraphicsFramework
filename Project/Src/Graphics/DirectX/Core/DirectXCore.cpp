#include "DirectXCore.h"

#include <cassert>
#include <cmath>
#include <cstring>
#include <utility>
#include <vector>

#include "Graphics/DirectX/Device/Device.h"
#include "Graphics/DirectX/Command/Command.h"
#include "Graphics/DirectX/DescriptorHeap/DescriptorHeapFactory.h"
#include "Graphics/DirectX/Viewmanagers/RTVManager/RTVManager.h"
#include "Graphics/DirectX/Viewmanagers/DSVManager/DSVManager.h"
#include "Graphics/DirectX/Viewmanagers/SRVUAVManager/SRVUAVManager.h"
#include "Graphics/DirectX/ResourceFactory/ResourceFactory.h"
#include "Graphics/DirectX/Viewport/Viewport.h"
#include "Graphics/DirectX/ScissorRect/ScissorRect.h"
#include "Graphics/DirectX/SwapChain/SwapChain.h"
#include "Graphics/DirectX/DepthStencil/DepthStencil.h"
#include "Graphics/DirectX/Fence/Fence.h"
#include "Graphics/DirectX/ShaderCompiler/ShaderCompiler.h"
#include "Graphics/Pipeline/Manager/PipelineManager.h"
#include "Graphics/Pipeline/Pipeline.h"
#include "Graphics/RenderTexture/RenderTexture.h"
#include "Graphics/RenderTexture/RenderTextureManager.h"
#include "Graphics/Light/System/DirectionalLightSystem.h"
#include "Graphics/Light/System/PointLightSystem.h"
#include "Graphics/Light/System/ToonLightingSystem.h"
#include "Graphics/Camera/System/Camera3DSystem.h"
#include "Graphics/Skybox/System/SkyboxSystem.h"
#include "Graphics/Shadow/System/ShadowMapSystem.h"
#include "Graphics/RenderPass/RenderPassTargetResource.h"
#include "Graphics/RenderPass/RenderPassTypes.h"
#include "LGF/Graphics/Graphics3D.h"

using namespace LGF;

namespace {
	constexpr char kSceneColorName[] = "SceneColor";
	constexpr char kGBufferAlbedoName[] = "GBufferAlbedo";
	constexpr char kGBufferNormalName[] = "GBufferNormal";
	constexpr char kGBufferMaterialName[] = "GBufferMaterial";
	constexpr char kFullscreenToneMappingPipelineName[] = "FullscreenToneMapping";
	constexpr char kFullscreenDepthPipelineName[] = "FullscreenDepth";
	constexpr char kFullscreenLightingPipelineName[] = "FullscreenLighting";
	constexpr char kSceneColorShaderName[] = "gSceneColor";
	constexpr char kDepthTextureShaderName[] = "gDepthTexture";
	constexpr char kGBufferAlbedoShaderName[] = "gGBufferAlbedo";
	constexpr char kGBufferNormalShaderName[] = "gGBufferNormal";
	constexpr char kGBufferMaterialShaderName[] = "gGBufferMaterial";
	constexpr char kDirectionalLightShaderName[] = "DirectionalLightData";
	constexpr char kPointLightsShaderName[] = "gPointLights";
	constexpr char kPointLightCountShaderName[] = "PointLightCountData";
	constexpr char kToonLightingShaderName[] = "ToonLightingData";
	constexpr char kToonMaterialsShaderName[] = "gToonMaterials";
	constexpr char kCameraShaderName[] = "gCamera";
	constexpr char kSkyboxShaderName[] = "SkyboxData";
	constexpr char kShadowMapShaderName[] = "gShadowMap";
	constexpr char kShadowCameraShaderName[] = "gShadowCamera";
	constexpr char kToneMappingShaderName[] = "ToneMappingData";
	constexpr char kLinearFogShaderName[] = "LinearFogData";
	constexpr size_t kConstantBufferAlignment = 256u;
}

DirectXCore::DirectXCore(
	void* windowHandle,
	uint32_t width,
	uint32_t height,
	bool multiFrameContextEnabled,
	bool vsyncEnabled,
	bool gpuBasedValidationEnabled) :
	renderWidth_(width),
	renderHeight_(height),
	multiFrameContextEnabled_(multiFrameContextEnabled),
	vsyncEnabled_(vsyncEnabled),
	gpuBasedValidationEnabled_(gpuBasedValidationEnabled),
	windowHandle_(windowHandle) {
}

DirectXCore::~DirectXCore() = default;

bool DirectXCore::Initialize(std::wstring& message) {
	message.clear();
	device_ = std::make_unique<Device>(gpuBasedValidationEnabled_);
	command_ = std::make_unique<Command>(*device_);
	descriptorHeapFactory_ = std::make_unique<DescriptorHeapFactory>(*device_);
	rtvManager_ = std::make_unique<RTVManager>(*device_, *descriptorHeapFactory_);
	dsvManager_ = std::make_unique<DSVManager>(*device_, *descriptorHeapFactory_);
	srvUavManager_ = std::make_unique<SRVUAVManager>(*device_, *descriptorHeapFactory_);
	resourceFactory_ = std::make_unique<ResourceFactory>(*device_);
	viewport_ = std::make_unique<Viewport>(*command_);
	scissorRect_ = std::make_unique<ScissorRect>(*command_);
	swapChain_ = std::make_unique<SwapChain>(
		windowHandle_,
		renderWidth_,
		renderHeight_,
		*device_,
		*command_,
		*rtvManager_,
		*viewport_,
		*scissorRect_,
		vsyncEnabled_);
	depthStencil_ = std::make_unique<DepthStencil>(*resourceFactory_, *dsvManager_, *srvUavManager_);
	fence_ = std::make_unique<Fence>(*device_, *command_);
	shaderCompiler_ = std::make_unique<ShaderCompiler>();
	renderTextureManager_ = std::make_unique<RenderTextureManager>(
		*resourceFactory_,
		*rtvManager_,
		*srvUavManager_);

	switch (device_->Initialize()) {
	case Device::InitializeResult::kFactoryCreateFailed:
		message = L"DXGIの初期化に失敗しました。";
		return false;
	case Device::InitializeResult::kAdapterNotFound:
		message = L"使用できるGPUが見つかりません。";
		return false;
	case Device::InitializeResult::kDeviceCreateFailed:
		message = L"DirectX 12デバイスを作成できません。GPUとドライバーを確認してください。";
		return false;
	case Device::InitializeResult::kRequiredFeaturesUnsupported:
		message = L"GPUの必須機能が不足しています。\nMesh Shader Tier 1、Shader Model 6.6、Resource Binding Tier 3が必要です。";
		return false;
	case Device::InitializeResult::kSuccess:
		break;
	}
	if (!command_->Initialize()) {
		return false;
	}
	rtvManager_->Initialize();
	dsvManager_->Initialize();
	srvUavManager_->Initialize();
	if (!swapChain_->Initialize()) {
		return false;
	}
	depthStencil_->Initialize(renderWidth_, renderHeight_);
	if (!fence_->Initialize()) {
		return false;
	}
	if (!shaderCompiler_->Initialize()) {
		return false;
	}

	if (!toneMappingResources_.Initialize(*resourceFactory_, kConstantBufferAlignment)) {
		return false;
	}
	SetExposure(0.0f);
	if (!linearFogResources_.Initialize(
		*resourceFactory_,
		static_cast<size_t>(kRenderPassConstantBufferStride) * kMaxRenderPassCount)) {
		return false;
	}

	RenderTextureDesc sceneColorDesc{};
	sceneColorDesc.width = renderWidth_;
	sceneColorDesc.height = renderHeight_;
	sceneColorDesc.resourceFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
	sceneColorDesc.rtvFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
	sceneColorDesc.srvFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
	sceneColor_ = renderTextureManager_->Create(kSceneColorName, sceneColorDesc);
	if (!sceneColor_) {
		return false;
	}

	RenderTextureDesc gBufferAlbedoDesc{};
	gBufferAlbedoDesc.width = renderWidth_;
	gBufferAlbedoDesc.height = renderHeight_;
	gBufferAlbedo_ = renderTextureManager_->Create(kGBufferAlbedoName, gBufferAlbedoDesc);
	if (!gBufferAlbedo_) {
		return false;
	}

	RenderTextureDesc gBufferNormalDesc{};
	gBufferNormalDesc.width = renderWidth_;
	gBufferNormalDesc.height = renderHeight_;
	gBufferNormalDesc.resourceFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
	gBufferNormalDesc.rtvFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
	gBufferNormalDesc.srvFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
	gBufferNormalDesc.clearColor = { 0.0f, 1.0f, 0.0f, 1.0f };
	gBufferNormal_ = renderTextureManager_->Create(kGBufferNormalName, gBufferNormalDesc);
	if (!gBufferNormal_) {
		return false;
	}

	RenderTextureDesc gBufferMaterialDesc{};
	gBufferMaterialDesc.width = renderWidth_;
	gBufferMaterialDesc.height = renderHeight_;
	gBufferMaterialDesc.resourceFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
	gBufferMaterialDesc.rtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
	gBufferMaterialDesc.srvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
	gBufferMaterialDesc.clearColor = { 1.0f, 1.0f, 0.0f, 1.0f };
	gBufferMaterial_ = renderTextureManager_->Create(kGBufferMaterialName, gBufferMaterialDesc);
	if (!gBufferMaterial_) {
		return false;
	}

	return true;
}

bool DirectXCore::BeginFrame() {
	const uint32_t backBufferIndex = swapChain_->GetCurrentBackBufferIndex();
	currentFrameContextIndex_ = multiFrameContextEnabled_ ? backBufferIndex : 0u;
	FrameContext& frameContext = command_->GetFrameContext(currentFrameContextIndex_);
	fence_->Wait(frameContext.fenceValue);
	frameContext.retainedResources.clear();
	command_->BeginFrame(currentFrameContextIndex_);
	swapChain_->BeginFrame();
	linearFogData_ = {};
	*reinterpret_cast<ToneMappingForGPU*>(
		toneMappingResources_.GetMappedData(currentFrameContextIndex_)) = toneMappingData_;

	RenderTexture* renderTargets[] = { gBufferAlbedo_, gBufferNormal_, gBufferMaterial_ };
	SetRenderTargets(renderTargets);
	ClearRenderTargets(renderTargets);

	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = depthStencil_->GetDSVHandleCPU();
	command_->GetList()->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

	viewport_->BeginFrame(renderWidth_, renderHeight_);
	scissorRect_->BeginFrame(renderWidth_, renderHeight_);
	return true;
}

void DirectXCore::SetRenderTargets(std::span<RenderTexture* const> renderTextures, bool useDepthStencil) {
	assert(!renderTextures.empty());

	std::vector<D3D12_CPU_DESCRIPTOR_HANDLE> rtvHandles;
	rtvHandles.reserve(renderTextures.size());

	// RenderTextureをRenderTarget状態へ遷移
	for (RenderTexture* renderTexture : renderTextures) {
		assert(renderTexture);
		renderTexture->Transition(command_->GetList(), D3D12_RESOURCE_STATE_RENDER_TARGET);
		rtvHandles.push_back(renderTexture->GetRTVHandleCPU());
	}

	// DepthStencilの設定
	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle{};
	D3D12_CPU_DESCRIPTOR_HANDLE* dsvHandlePtr = nullptr;
	if (useDepthStencil) {
		depthStencil_->Transition(command_->GetList(), D3D12_RESOURCE_STATE_DEPTH_WRITE);
		dsvHandle = depthStencil_->GetDSVHandleCPU();
		dsvHandlePtr = &dsvHandle;
	}

	// RenderTarget配列の設定
	command_->GetList()->OMSetRenderTargets(
		static_cast<UINT>(rtvHandles.size()),
		rtvHandles.data(),
		false,
		dsvHandlePtr);
}

void DirectXCore::ClearRenderTargets(std::span<RenderTexture* const> renderTextures) {
	assert(!renderTextures.empty());

	// RenderTexture配列のクリア
	for (RenderTexture* renderTexture : renderTextures) {
		assert(renderTexture);
		renderTexture->Clear(command_->GetList());
	}
}

void DirectXCore::BeginRenderPass(const RenderPassTargetResource& target) {
	RenderTexture* renderTargets[] = {
		target.gBufferAlbedo.get(),
		target.gBufferNormal.get(),
		target.gBufferMaterial.get() };
	for (RenderTexture* renderTarget : renderTargets) {
		renderTarget->Transition(command_->GetList(), D3D12_RESOURCE_STATE_RENDER_TARGET);
		renderTarget->Clear(command_->GetList());
	}
	target.depthStencil->Transition(command_->GetList(), D3D12_RESOURCE_STATE_DEPTH_WRITE);
	D3D12_CPU_DESCRIPTOR_HANDLE rtvs[] = {
		renderTargets[0]->GetRTVHandleCPU(),
		renderTargets[1]->GetRTVHandleCPU(),
		renderTargets[2]->GetRTVHandleCPU() };
	const D3D12_CPU_DESCRIPTOR_HANDLE dsv = target.depthStencil->GetDSVHandleCPU();
	command_->GetList()->OMSetRenderTargets(_countof(rtvs), rtvs, false, &dsv);
	command_->GetList()->ClearDepthStencilView(
		dsv,
		D3D12_CLEAR_FLAG_DEPTH,
		1.0f,
		0u,
		0u,
		nullptr);
	viewport_->BeginFrame(target.width, target.height);
	scissorRect_->BeginFrame(target.width, target.height);
}

void DirectXCore::DrawLightingToRenderTarget(
	const RenderPassTargetResource& target,
	PipelineManager& pipelineManager,
	DirectionalLightSystem& lightSystem,
	PointLightSystem& pointLightSystem,
	ToonLightingSystem& toonLightingSystem,
	Camera3DSystem& cameraSystem,
	SkyboxSystem& skyboxSystem,
	ShadowMapSystem& shadowMapSystem) {

	Pipeline* pipeline = pipelineManager.GetPipeline(kFullscreenLightingPipelineName);
	assert(pipeline && pipeline->IsValid());
	ID3D12GraphicsCommandList* commandList = command_->GetList();
	ID3D12GraphicsCommandList6* commandList6 = command_->GetList6();

	target.gBufferAlbedo->Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	target.gBufferNormal->Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	target.gBufferMaterial->Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	target.depthStencil->Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	target.sceneColor->Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
	target.sceneColor->Clear(commandList);

	const D3D12_CPU_DESCRIPTOR_HANDLE rtv = target.sceneColor->GetRTVHandleCPU();
	commandList->OMSetRenderTargets(1u, &rtv, false, nullptr);
	commandList->SetPipelineState(pipeline->GetPipelineState());
	commandList->SetGraphicsRootSignature(pipeline->GetRootSignature());
	commandList->SetGraphicsRootDescriptorTable(
		pipeline->GetRootIndex(kGBufferAlbedoShaderName), target.gBufferAlbedo->GetSRVHandleGPU());
	commandList->SetGraphicsRootDescriptorTable(
		pipeline->GetRootIndex(kGBufferNormalShaderName), target.gBufferNormal->GetSRVHandleGPU());
	commandList->SetGraphicsRootDescriptorTable(
		pipeline->GetRootIndex(kGBufferMaterialShaderName), target.gBufferMaterial->GetSRVHandleGPU());
	commandList->SetGraphicsRootDescriptorTable(
		pipeline->GetRootIndex(kDepthTextureShaderName), target.depthStencil->GetSRVHandleGPU());
	lightSystem.Bind(commandList, pipeline->GetRootIndex(kDirectionalLightShaderName));
	pointLightSystem.Bind(
		commandList,
		pipeline->GetRootIndex(kPointLightsShaderName),
		pipeline->GetRootIndex(kPointLightCountShaderName));
	toonLightingSystem.Bind(
		commandList,
		pipeline->GetRootIndex(kToonLightingShaderName),
		pipeline->GetRootIndex(kToonMaterialsShaderName));
	cameraSystem.Bind(commandList, pipeline->GetRootIndex(kCameraShaderName));
	skyboxSystem.Bind(commandList, pipeline->GetRootIndex(kSkyboxShaderName));
	commandList->SetGraphicsRootDescriptorTable(
		pipeline->GetRootIndex(kShadowMapShaderName), shadowMapSystem.GetShadowMapHandleGPU());
	shadowMapSystem.BindCascadeData(commandList, pipeline->GetRootIndex(kShadowCameraShaderName));
	commandList->SetGraphicsRootConstantBufferView(
		pipeline->GetRootIndex(kLinearFogShaderName),
		GetLinearFogAddress(cameraSystem.GetActiveRenderPass()));
	commandList6->DispatchMesh(1u, 1u, 1u);
	target.sceneColor->Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

	pipeline = pipelineManager.GetPipeline(kFullscreenToneMappingPipelineName);
	assert(pipeline && pipeline->IsValid());
	target.output->Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
	target.output->Clear(commandList);
	const D3D12_CPU_DESCRIPTOR_HANDLE outputRtv = target.output->GetRTVHandleCPU();
	commandList->OMSetRenderTargets(1u, &outputRtv, false, nullptr);
	commandList->SetPipelineState(pipeline->GetPipelineState());
	commandList->SetGraphicsRootSignature(pipeline->GetRootSignature());
	commandList->SetGraphicsRootDescriptorTable(
		pipeline->GetRootIndex(kSceneColorShaderName), target.sceneColor->GetSRVHandleGPU());
	commandList->SetGraphicsRootConstantBufferView(
		pipeline->GetRootIndex(kToneMappingShaderName),
		toneMappingResources_.GetGPUVirtualAddress(currentFrameContextIndex_));
	commandList6->DispatchMesh(1u, 1u, 1u);
	target.output->Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void DirectXCore::DrawLightingToSceneColor(
	PipelineManager& pipelineManager,
	DirectionalLightSystem& lightSystem,
	PointLightSystem& pointLightSystem,
	ToonLightingSystem& toonLightingSystem,
	Camera3DSystem& cameraSystem,
	SkyboxSystem& skyboxSystem,
	ShadowMapSystem& shadowMapSystem) {
	assert(sceneColor_);
	assert(gBufferAlbedo_);
	assert(gBufferNormal_);
	assert(gBufferMaterial_);

	Pipeline* pipeline = pipelineManager.GetPipeline(kFullscreenLightingPipelineName);
	assert(pipeline);
	assert(pipeline->IsValid());

	ID3D12GraphicsCommandList* commandList = command_->GetList();
	ID3D12GraphicsCommandList6* commandList6 = command_->GetList6();
	assert(commandList6);

	// GBufferをShaderResource状態へ遷移
	gBufferAlbedo_->Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	gBufferNormal_->Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	gBufferMaterial_->Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	depthStencil_->Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

	// SceneColorをRenderTarget状態へ遷移
	sceneColor_->Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);

	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = sceneColor_->GetRTVHandleCPU();
	commandList->OMSetRenderTargets(1, &rtvHandle, false, nullptr);

	commandList->SetPipelineState(pipeline->GetPipelineState());
	commandList->SetGraphicsRootSignature(pipeline->GetRootSignature());
	commandList->SetGraphicsRootDescriptorTable(
		pipeline->GetRootIndex(kGBufferAlbedoShaderName),
		gBufferAlbedo_->GetSRVHandleGPU());
	commandList->SetGraphicsRootDescriptorTable(
		pipeline->GetRootIndex(kGBufferNormalShaderName),
		gBufferNormal_->GetSRVHandleGPU());
	commandList->SetGraphicsRootDescriptorTable(
		pipeline->GetRootIndex(kGBufferMaterialShaderName),
		gBufferMaterial_->GetSRVHandleGPU());
	commandList->SetGraphicsRootDescriptorTable(
		pipeline->GetRootIndex(kDepthTextureShaderName),
		depthStencil_->GetSRVHandleGPU());
	lightSystem.Bind(commandList, pipeline->GetRootIndex(kDirectionalLightShaderName));
	pointLightSystem.Bind(
		commandList,
		pipeline->GetRootIndex(kPointLightsShaderName),
		pipeline->GetRootIndex(kPointLightCountShaderName));
	toonLightingSystem.Bind(
		commandList,
		pipeline->GetRootIndex(kToonLightingShaderName),
		pipeline->GetRootIndex(kToonMaterialsShaderName));
	cameraSystem.Bind(commandList, pipeline->GetRootIndex(kCameraShaderName));
	skyboxSystem.Bind(commandList, pipeline->GetRootIndex(kSkyboxShaderName));
	commandList->SetGraphicsRootDescriptorTable(
		pipeline->GetRootIndex(kShadowMapShaderName),
		shadowMapSystem.GetShadowMapHandleGPU());
	shadowMapSystem.BindCascadeData(commandList, pipeline->GetRootIndex(kShadowCameraShaderName));
	commandList->SetGraphicsRootConstantBufferView(
		pipeline->GetRootIndex(kLinearFogShaderName),
		GetLinearFogAddress(0u));

	commandList6->DispatchMesh(1, 1, 1);
}

void DirectXCore::DrawSceneToSwapChain(PipelineManager& pipelineManager) {
	assert(sceneColor_);

	Pipeline* pipeline = pipelineManager.GetPipeline(kFullscreenToneMappingPipelineName);
	assert(pipeline);
	assert(pipeline->IsValid());

	ID3D12GraphicsCommandList* commandList = command_->GetList();
	ID3D12GraphicsCommandList6* commandList6 = command_->GetList6();
	assert(commandList6);

	// SceneColorをShaderResource状態へ遷移
	sceneColor_->Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = swapChain_->GetCurrentBackBufferRTVHandle();
	commandList->OMSetRenderTargets(1, &rtvHandle, false, nullptr);

	commandList->SetPipelineState(pipeline->GetPipelineState());
	commandList->SetGraphicsRootSignature(pipeline->GetRootSignature());
	commandList->SetGraphicsRootDescriptorTable(
		pipeline->GetRootIndex(kSceneColorShaderName),
		sceneColor_->GetSRVHandleGPU());
	commandList->SetGraphicsRootConstantBufferView(
		pipeline->GetRootIndex(kToneMappingShaderName),
		toneMappingResources_.GetGPUVirtualAddress(currentFrameContextIndex_));

	commandList6->DispatchMesh(1, 1, 1);
}

void DirectXCore::BeginTransparentPass() {
	// ライティングで参照した深度をDSVとして再使用する。PSO側では深度を書き込まない。
	auto* commandList = command_->GetList();
	depthStencil_->Transition(commandList, D3D12_RESOURCE_STATE_DEPTH_WRITE);
	sceneColor_->Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
	const auto rtv = sceneColor_->GetRTVHandleCPU();
	const auto dsv = depthStencil_->GetDSVHandleCPU();
	commandList->OMSetRenderTargets(1, &rtv, false, &dsv);
}

void DirectXCore::RestoreGBufferRenderTargets() {
	RenderTexture* renderTargets[] = { gBufferAlbedo_, gBufferNormal_, gBufferMaterial_ };
	SetRenderTargets(renderTargets);
	viewport_->BeginFrame(renderWidth_, renderHeight_);
	scissorRect_->BeginFrame(renderWidth_, renderHeight_);
}

void DirectXCore::SetExposure(float exposureEV) {
	toneMappingData_.exposureEV = std::isfinite(exposureEV) ? exposureEV : 0.0f;
}

void DirectXCore::SetLinearFog(const LinearFogSettings& fog) {
	linearFogData_ = MakeLinearFogData(fog);
}

DirectXCore::LinearFogForGPU DirectXCore::MakeLinearFogData(const LinearFogSettings& fog) {
	if (!fog.enabled ||
		!std::isfinite(fog.startDistance) || !std::isfinite(fog.endDistance) ||
		fog.startDistance < 0.0f || fog.endDistance <= fog.startDistance) {
		return {};
	}

	return {
		.color = {
			std::isfinite(fog.color.x) && fog.color.x > 0.0f ? fog.color.x : 0.0f,
			std::isfinite(fog.color.y) && fog.color.y > 0.0f ? fog.color.y : 0.0f,
			std::isfinite(fog.color.z) && fog.color.z > 0.0f ? fog.color.z : 0.0f,
		},
		.enabled = 1u,
		.startDistance = fog.startDistance,
		.endDistance = fog.endDistance,
	};
}

void DirectXCore::UploadLinearFog(uint32_t renderPassIndex, const LinearFogSettings* fog) {
	assert(renderPassIndex < kMaxRenderPassCount);
	const LinearFogForGPU data = fog ? MakeLinearFogData(*fog) : linearFogData_;
	std::byte* mappedData = linearFogResources_.GetMappedData(currentFrameContextIndex_);
	std::memcpy(
		mappedData + static_cast<size_t>(renderPassIndex) * kRenderPassConstantBufferStride,
		&data,
		sizeof(data));
}

D3D12_GPU_VIRTUAL_ADDRESS DirectXCore::GetLinearFogAddress(uint32_t renderPassIndex) const {
	assert(renderPassIndex < kMaxRenderPassCount);
	return linearFogResources_.GetGPUVirtualAddress(currentFrameContextIndex_) +
		static_cast<uint64_t>(renderPassIndex) * kRenderPassConstantBufferStride;
}

void DirectXCore::DrawDepthToSwapChain(PipelineManager& pipelineManager) {
	Pipeline* pipeline = pipelineManager.GetPipeline(kFullscreenDepthPipelineName);
	assert(pipeline);
	assert(pipeline->IsValid());

	ID3D12GraphicsCommandList* commandList = command_->GetList();
	ID3D12GraphicsCommandList6* commandList6 = command_->GetList6();
	assert(commandList6);

	// DepthStencilをShaderResource状態へ遷移
	depthStencil_->Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = swapChain_->GetCurrentBackBufferRTVHandle();
	commandList->OMSetRenderTargets(1, &rtvHandle, false, nullptr);

	commandList->SetPipelineState(pipeline->GetPipelineState());
	commandList->SetGraphicsRootSignature(pipeline->GetRootSignature());
	commandList->SetGraphicsRootDescriptorTable(
		pipeline->GetRootIndex(kDepthTextureShaderName),
		depthStencil_->GetSRVHandleGPU());

	commandList6->DispatchMesh(1, 1, 1);
}

void DirectXCore::EndFrame() {
	swapChain_->EndFrame();
	command_->EndFrame();
	swapChain_->Present();
	command_->GetFrameContext(currentFrameContextIndex_).fenceValue = fence_->Signal();
}

void DirectXCore::Finalize() {
	WaitIdleAndReleaseFrameResources();
	if (renderTextureManager_) {
		renderTextureManager_->Finalize();
	}
	toneMappingResources_.Finalize();
	linearFogResources_.Finalize();
	sceneColor_ = nullptr;
	gBufferAlbedo_ = nullptr;
	gBufferNormal_ = nullptr;
	gBufferMaterial_ = nullptr;
	renderTextureManager_.reset();
	shaderCompiler_.reset();
	fence_.reset();
	depthStencil_.reset();
	swapChain_.reset();
	scissorRect_.reset();
	viewport_.reset();
	resourceFactory_.reset();
	srvUavManager_.reset();
	dsvManager_.reset();
	rtvManager_.reset();
	descriptorHeapFactory_.reset();
	command_.reset();
	device_.reset();
}

bool DirectXCore::Resize(uint32_t width, uint32_t height) {
	if (width == 0 || height == 0) {
		return false;
	}

	if (width == renderWidth_ && height == renderHeight_) {
		return true;
	}

	WaitIdle();

	if (!swapChain_->Resize(width, height)) {
		return false;
	}

	depthStencil_->Resize(width, height);
	if (!renderTextureManager_->ResizeAll(width, height)) {
		return false;
	}

	sceneColor_ = renderTextureManager_->Get(kSceneColorName);
	gBufferAlbedo_ = renderTextureManager_->Get(kGBufferAlbedoName);
	gBufferNormal_ = renderTextureManager_->Get(kGBufferNormalName);
	gBufferMaterial_ = renderTextureManager_->Get(kGBufferMaterialName);
	renderWidth_ = width;
	renderHeight_ = height;
	return true;
}

uint32_t DirectXCore::GetRenderWidth() const {
	return renderWidth_;
}

uint32_t DirectXCore::GetRenderHeight() const {
	return renderHeight_;
}

uint32_t DirectXCore::GetCurrentFrameContextIndex() const {
	return currentFrameContextIndex_;
}

uint32_t DirectXCore::GetFrameContextCountInUse() const {
	return multiFrameContextEnabled_ ? kFrameContextCount : 1u;
}

void DirectXCore::WaitIdle() {
	if (fence_ && fence_->IsInitialized()) {
		fence_->WaitIdle();
	}
}

void DirectXCore::WaitIdleAndReleaseFrameResources() {
	WaitIdle();
	if (command_) {
		for (uint32_t frameIndex = 0u; frameIndex < kFrameContextCount; ++frameIndex) {
			command_->GetFrameContext(frameIndex).retainedResources.clear();
		}
	}
}

void DirectXCore::KeepAliveForCurrentFrame(std::shared_ptr<const void> resource) {
	if (resource) {
		command_->GetFrameContext(currentFrameContextIndex_).retainedResources.push_back(std::move(resource));
	}
}

ID3D12Device* DirectXCore::GetDevice() {
	return device_->GetDevice();
}

ID3D12GraphicsCommandList* DirectXCore::GetCommandList() {
	return command_->GetList();
}

ID3D12GraphicsCommandList6* DirectXCore::GetCommandList6() {
	return command_->GetList6();
}

ID3D12CommandQueue* LGF::DirectXCore::GetCommandQueue() {
	return command_->GetQueue();
}

DirectXCore::ResMgr DirectXCore::GetResMgr() {
	return ResMgr(rtvManager_.get(), dsvManager_.get(), srvUavManager_.get());
}

ResourceFactory* DirectXCore::GetResourceFactory() {
	return resourceFactory_.get();
}

ShaderCompiler* DirectXCore::GetShaderCompiler() {
	return shaderCompiler_.get();
}

RenderTextureManager* DirectXCore::GetRenderTextureManager() {
	return renderTextureManager_.get();
}

RenderTexture* DirectXCore::GetSceneColor() {
	return sceneColor_;
}

RenderTexture* DirectXCore::GetGBufferAlbedo() {
	return gBufferAlbedo_;
}

RenderTexture* DirectXCore::GetGBufferNormal() {
	return gBufferNormal_;
}

RenderTexture* DirectXCore::GetGBufferMaterial() {
	return gBufferMaterial_;
}

DepthStencil* DirectXCore::GetDepthStencil() {
	return depthStencil_.get();
}

D3D12_CPU_DESCRIPTOR_HANDLE DirectXCore::GetCurrentBackBufferRTVHandle() {
	return swapChain_->GetCurrentBackBufferRTVHandle();
}

void DirectXCore::SetViewportAndScissor(uint32_t width, uint32_t height) {
	viewport_->BeginFrame(width, height);
	scissorRect_->BeginFrame(width, height);
}
