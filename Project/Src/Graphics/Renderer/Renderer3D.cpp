#include "Renderer3D.h"

#include <algorithm>
#include <stdexcept>

#include "Graphics/Drawer/IDrawer.h"
#include "Graphics/Drawer/3D/Base/BaseDrawer3D.h"
#include "Graphics/Drawer/3D/Particle/ParticleDrawer3D.h"
#include "Graphics/Drawer/3D/Particle/GpuParticleDrawer3D.h"
#include "Graphics/Drawer/3D/Font/FontDrawer3D.h"
#include "Graphics/Font/FontLayout.h"
#include "Graphics/Font/FontResource.h"
#include "LGF/Graphics/Billboard3D.h"
#include "LGF/Graphics/Font3D.h"
#include "Graphics/Pipeline/Manager/PipelineManager.h"
#include "Graphics/Shadow/System/ShadowMapSystem.h"
#include "Graphics/RenderPass/RenderPassTargetResource.h"
#include "Graphics/RenderTexture/RenderTexture.h"
#include "Graphics/DirectX/DepthStencil/DepthStencil.h"
#include "Graphics/DirectX/ResourceFactory/ResourceFactory.h"
#include "Graphics/DirectX/Core/DirectXCore.h"
#include "Graphics/Camera/System/Camera3DSystem.h"
#include "Graphics/Light/System/ToonLightingSystem.h"
#include "LGF/Graphics/RenderTargetTexture.h"
#include "LGF/Graphics/Texture.h"

#include "Graphics/Drawer/3D/Primitive/Box/BoxDrawer3D.h"
#include "Graphics/Drawer/3D/Primitive/Capsule/CapsuleDrawer3D.h"
#include "Graphics/Drawer/3D/Primitive/Cone/ConeDrawer3D.h"
#include "Graphics/Drawer/3D/Primitive/Cylinder/CylinderDrawer3D.h"
#include "Graphics/Drawer/3D/Primitive/Ground/GroundDrawer3D.h"
#include "Graphics/Drawer/3D/Primitive/Line/LineDrawer3D.h"
#include "Graphics/Drawer/3D/Debug/MeshletBounds/MeshletBoundsDrawer3D.h"
#include "Graphics/Drawer/3D/Model/ModelDrawer3D.h"
#include "Graphics/Drawer/3D/Primitive/Plane/PlaneDrawer3D.h"
#include "Graphics/Drawer/3D/Primitive/Sphere/SphereDrawer3D.h"
#include "Graphics/Drawer/3D/Primitive/SphericalCap/SphericalCapDrawer3D.h"
#include "Graphics/Drawer/3D/Primitive/SphericalShellCap/SphericalShellCapDrawer3D.h"
#include "Graphics/Drawer/3D/Primitive/Triangle/TriangleDrawer3D.h"
#include "LGF/Graphics/Box3D.h"
#include "LGF/Graphics/Capsule3D.h"
#include "LGF/Graphics/Cone3D.h"
#include "LGF/Graphics/Cylinder3D.h"
#include "LGF/Graphics/Ground3D.h"
#include "LGF/Graphics/Line3D.h"
#include "LGF/Graphics/Model.h"
#include "LGF/Graphics/Plane3D.h"
#include "LGF/Graphics/Sphere3D.h"
#include "LGF/Graphics/SphericalCap3D.h"
#include "LGF/Graphics/SphericalShellCap3D.h"
#include "LGF/Graphics/Triangle3D.h"
#include "LGF/Graphics/UIPanel3D.h"

#include "Graphics/Model/ModelResource.h"

#include "LGF/Math/MathUtils.h"

using namespace LGF;

namespace {
	constexpr uint32_t kMaterialUnlit = 1u << 0;
}

Renderer3D::Renderer3D(Graphics3DContext context) :
	context_(context) {
}

Renderer3D::~Renderer3D() = default;

bool Renderer3D::Initialize() {
	particleDrawer_ = std::make_unique<ParticleDrawer3D>(context_);
	particleDrawer_->Initialize();
	fontDrawer_ = std::make_unique<FontDrawer3D>(context_);
	fontDrawer_->Initialize();
	gpuParticleDrawer_ = std::make_unique<GpuParticleDrawer3D>(context_);
	if (!gpuParticleDrawer_->Initialize()) {
		return false;
	}
	// レンダラーを作成
	boxDrawer_ = std::make_unique<BoxDrawer3D>(context_);
	boxDrawer_->Initialize();
	capsuleDrawer_ = std::make_unique<CapsuleDrawer3D>(context_);
	capsuleDrawer_->Initialize();
	coneDrawer_ = std::make_unique<ConeDrawer3D>(context_);
	coneDrawer_->Initialize();
	cylinderDrawer_ = std::make_unique<CylinderDrawer3D>(context_);
	cylinderDrawer_->Initialize();
	groundDrawer_ = std::make_unique<GroundDrawer3D>(context_);
	groundDrawer_->Initialize();
	lineDrawer_ = std::make_unique<LineDrawer3D>(context_);
	lineDrawer_->Initialize();
	meshletBoundsDrawer_ = std::make_unique<MeshletBoundsDrawer3D>(context_);
	meshletBoundsDrawer_->Initialize();
	modelDrawer_ = std::make_unique<ModelDrawer3D>(context_);
	modelDrawer_->Initialize();
	planeDrawer_ = std::make_unique<PlaneDrawer3D>(context_);
	planeDrawer_->Initialize();
	uiPanelDrawer_ = std::make_unique<PlaneDrawer3D>(context_, "UIPanel3D");
	uiPanelDrawer_->Initialize();
	sphereDrawer_ = std::make_unique<SphereDrawer3D>(context_);
	sphereDrawer_->Initialize();
	sphericalCapDrawer_ = std::make_unique<SphericalCapDrawer3D>(context_);
	sphericalCapDrawer_->Initialize();
	sphericalShellCapDrawer_ = std::make_unique<SphericalShellCapDrawer3D>(context_);
	sphericalShellCapDrawer_->Initialize();
	triangleDrawer_ = std::make_unique<TriangleDrawer3D>(context_);
	triangleDrawer_->Initialize();
	// 更新用リストに追加
	drawerList_.push_back(boxDrawer_.get());
	drawerList_.push_back(capsuleDrawer_.get());
	drawerList_.push_back(coneDrawer_.get());
	drawerList_.push_back(cylinderDrawer_.get());
	drawerList_.push_back(groundDrawer_.get());
	drawerList_.push_back(lineDrawer_.get());
	drawerList_.push_back(modelDrawer_.get());
	drawerList_.push_back(meshletBoundsDrawer_.get());
	drawerList_.push_back(planeDrawer_.get());
	drawerList_.push_back(uiPanelDrawer_.get());
	drawerList_.push_back(sphereDrawer_.get());
	drawerList_.push_back(sphericalCapDrawer_.get());
	drawerList_.push_back(sphericalShellCapDrawer_.get());
	drawerList_.push_back(triangleDrawer_.get());

	return true;
}

void Renderer3D::BeginFrame() {
	renderPassCommands_.clear();
	activeRenderPassIndex_ = 0u;
	particleDrawer_->BeginFrame();
	fontDrawer_->BeginFrame();
	gpuParticleDrawer_->BeginFrame();
	for (const auto& drawer : drawerList_) {
		drawer->SetRecordingRenderPass(0u);
		drawer->BeginFrame();
	}
}

std::shared_ptr<RenderPassTargetResource> Renderer3D::CreateRenderTarget(
	const RenderTargetTextureDesc& desc,
	Texture& texture) {

	const uint32_t width = desc.width == 0u ? context_.directX.GetRenderWidth() : desc.width;
	const uint32_t height = desc.height == 0u ? context_.directX.GetRenderHeight() : desc.height;
	if (width == 0u || height == 0u) {
		return nullptr;
	}

	auto target = std::make_shared<RenderPassTargetResource>();
	target->width = width;
	target->height = height;
	auto managers = context_.directX.GetResMgr();
	auto makeTexture = [&]() {
		return std::make_unique<RenderTexture>(
			*context_.directX.GetResourceFactory(),
			*managers.rtv,
			*managers.srvuav);
	};

	RenderTextureDesc sceneDesc{};
	sceneDesc.width = width;
	sceneDesc.height = height;
	sceneDesc.resourceFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
	sceneDesc.rtvFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
	sceneDesc.srvFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
	sceneDesc.clearColor = desc.clearColor;
	target->sceneColor = makeTexture();
	if (!target->sceneColor->Initialize(sceneDesc)) {
		return nullptr;
	}
	RenderTextureDesc outputDesc{};
	outputDesc.width = width;
	outputDesc.height = height;
	outputDesc.clearColor = desc.clearColor;
	target->output = makeTexture();
	if (!target->output->Initialize(outputDesc)) {
		return nullptr;
	}

	RenderTextureDesc albedoDesc{};
	albedoDesc.width = width;
	albedoDesc.height = height;
	albedoDesc.clearColor = desc.clearColor;
	target->gBufferAlbedo = makeTexture();
	if (!target->gBufferAlbedo->Initialize(albedoDesc)) {
		return nullptr;
	}

	RenderTextureDesc normalDesc{};
	normalDesc.width = width;
	normalDesc.height = height;
	normalDesc.resourceFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
	normalDesc.rtvFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
	normalDesc.srvFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
	normalDesc.clearColor = { 0.0f, 1.0f, 0.0f, 1.0f };
	target->gBufferNormal = makeTexture();
	if (!target->gBufferNormal->Initialize(normalDesc)) {
		return nullptr;
	}

	RenderTextureDesc materialDesc{};
	materialDesc.width = width;
	materialDesc.height = height;
	materialDesc.resourceFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
	materialDesc.rtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
	materialDesc.srvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
	materialDesc.clearColor = { 1.0f, 1.0f, 0.0f, 1.0f };
	target->gBufferMaterial = makeTexture();
	if (!target->gBufferMaterial->Initialize(materialDesc)) {
		return nullptr;
	}

	target->depthStencil = std::make_unique<DepthStencil>(
		*context_.directX.GetResourceFactory(),
		*managers.dsv,
		*managers.srvuav);
	target->depthStencil->Initialize(width, height);

	texture.srvIndex_ = target->output->GetSRVIndex();
	texture.resource_ = target->output->GetResource();
	texture.isCubeMap_ = false;
	texture.renderTarget_ = target;
	renderTargets_.push_back(target);
	return target;
}

void Renderer3D::BeginRenderPass(RenderTargetTexture& renderTarget, const RenderPassSettings& settings) {
	if (activeRenderPassIndex_ != 0u) {
		throw std::logic_error("RenderPass cannot be nested.");
	}
	if (!renderTarget.resource_) {
		throw std::invalid_argument("RenderTargetTexture is not initialized.");
	}
	if (renderPassCommands_.size() + 1u >= kMaxRenderPassCount) {
		throw std::runtime_error("Too many RenderPasses were submitted in one frame.");
	}
	Camera3D renderPassCamera = settings.camera ? *settings.camera : context_.cameraSys.GetCamera();
	if (renderPassCamera.param.useWindowAspectRatio) {
		renderPassCamera.param.useWindowAspectRatio = false;
		renderPassCamera.param.aspectRatio =
			static_cast<float>(renderTarget.resource_->width) /
			static_cast<float>(renderTarget.resource_->height);
	}
	context_.directX.KeepAliveForCurrentFrame(renderTarget.resource_);
	renderPassCommands_.push_back({
		.target = renderTarget.resource_,
		.camera = renderPassCamera,
		.fog = settings.fog,
	});
	activeRenderPassIndex_ = static_cast<uint32_t>(renderPassCommands_.size());
	for (BaseDrawer3D* drawer : drawerList_) {
		drawer->SetRecordingRenderPass(activeRenderPassIndex_);
	}
}

void Renderer3D::EndRenderPass() {
	if (activeRenderPassIndex_ == 0u) {
		throw std::logic_error("RenderPass has not begun.");
	}
	activeRenderPassIndex_ = 0u;
	for (BaseDrawer3D* drawer : drawerList_) {
		drawer->SetRecordingRenderPass(0u);
	}
}

void Renderer3D::BeginRenderPassExecution(uint32_t renderPassIndex) {
	context_.cameraSys.SetActiveRenderPass(renderPassIndex);
}

void Renderer3D::PrepareRenderPasses() {
	for (BaseDrawer3D* drawer : drawerList_) {
		drawer->PrepareRenderPasses();
	}
}

void Renderer3D::InitializePendingRenderTargets() {
	ID3D12GraphicsCommandList* commandList = context_.directX.GetCommandList();
	for (auto it = renderTargets_.begin(); it != renderTargets_.end();) {
		const std::shared_ptr<RenderPassTargetResource> target = it->lock();
		if (!target) {
			it = renderTargets_.erase(it);
			continue;
		}
		if (!target->isOutputInitialized) {
			context_.directX.KeepAliveForCurrentFrame(target);
			target->output->Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
			target->output->Clear(commandList);
			target->output->Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
			target->isOutputInitialized = true;
		}
		++it;
	}
}

uint32_t Renderer3D::GetRenderPassCount() const {
	return static_cast<uint32_t>(renderPassCommands_.size());
}

const RenderPassTargetResource& Renderer3D::GetRenderPassTarget(uint32_t renderPassIndex) const {
	return *renderPassCommands_.at(renderPassIndex - 1u).target;
}

const Camera3D& Renderer3D::GetRenderPassCamera(uint32_t renderPassIndex) const {
	return renderPassCommands_.at(renderPassIndex - 1u).camera;
}

const LinearFogSettings* Renderer3D::GetRenderPassFog(uint32_t renderPassIndex) const {
	const auto& fog = renderPassCommands_.at(renderPassIndex - 1u).fog;
	return fog ? &*fog : nullptr;
}

bool Renderer3D::IsRenderPassActive() const {
	return activeRenderPassIndex_ != 0u;
}

void Renderer3D::EndFrame() {
	for (const auto& drawer : drawerList_) {
		drawer->EndFrame();
	}
}

void Renderer3D::DrawShadow(ShadowMapSystem& shadowMap) {
	boxDrawer_->DrawShadow(context_.pipelineMgr.GetPipeline("ShadowBox3D"), shadowMap, "gBox");
	capsuleDrawer_->DrawShadow(context_.pipelineMgr.GetPipeline("ShadowCapsule3D"), shadowMap, "gCapsule");
	coneDrawer_->DrawShadow(context_.pipelineMgr.GetPipeline("ShadowCone3D"), shadowMap, "gCone");
	cylinderDrawer_->DrawShadow(context_.pipelineMgr.GetPipeline("ShadowCylinder3D"), shadowMap, "gCylinder");
	groundDrawer_->DrawShadow(context_.pipelineMgr.GetPipeline("ShadowGround3D"), shadowMap, "gGround");
	modelDrawer_->DrawShadow(shadowMap);
	planeDrawer_->DrawShadow(context_.pipelineMgr.GetPipeline("ShadowPlane3D"), shadowMap, "gPlane");
	sphereDrawer_->DrawShadow(context_.pipelineMgr.GetPipeline("ShadowSphere3D"), shadowMap, "gSphere");
	sphericalCapDrawer_->DrawShadow(
		context_.pipelineMgr.GetPipeline("ShadowSphericalCap3D"),
		shadowMap,
		"gSphericalCap");
	sphericalShellCapDrawer_->DrawShadow(
		context_.pipelineMgr.GetPipeline("ShadowSphericalShellCap3D"),
		shadowMap,
		"gSphericalShellCap");
	triangleDrawer_->DrawShadow(context_.pipelineMgr.GetPipeline("ShadowTriangle3D"), shadowMap, "gTriangle");
}

void Renderer3D::DrawTransparent() {
	// GPU ParticleはCompute更新の直後に同じUAVをMesh Shaderから読む。
	// Font3Dもライティング後のSceneColorへ通常アルファ合成する。
	gpuParticleDrawer_->EndFrame();
	particleDrawer_->EndFrame();
	fontDrawer_->EndFrame();
}

void Renderer3D::AddBillboard(const Billboard3D& billboard, const Vector4& color, const Texture& texture) {
	if (activeRenderPassIndex_ != 0u) {
		throw std::logic_error("Billboard3D is not supported in a custom RenderPass.");
	}
	if (texture.isCubeMap_) {
		throw std::invalid_argument("Billboard3D requires a 2D texture.");
	}
	context_.directX.KeepAliveForCurrentFrame(texture.renderTarget_);
	ParticleBillboardForGPU data{};
	data.position = billboard.position;
	data.rotation = billboard.rotation;
	data.size = billboard.size;
	data.textureIndex = texture.srvIndex_;
	data.color = color;
	particleDrawer_->AddParticle(data);
}

void Renderer3D::AddFont(
	const Font3D& font,
	std::string_view text,
	const Vector3& position,
	const Font3DDrawOptions& options) {
	if (activeRenderPassIndex_ != 0u) {
		throw std::logic_error("Font3D is not supported in a custom RenderPass.");
	}

	if (!font.resource_ || font.resource_->atlasSrvIndex == UINT32_MAX) {
		throw std::invalid_argument("Font3D resource is not ready for drawing.");
	}

	const FontResource& resource = *font.resource_;
	const FontTextLayout layout = BuildFontTextLayout(resource, text);
	const Vector2 anchorOffset = layout.size * options.anchor;
	const Matrix4x4 rotation = Math::MakeRotateMatrix(options.rotation);
	const Vector3 right = Math::TransformNormal({ 1.0f, 0.0f, 0.0f }, rotation);
	const Vector3 up = Math::TransformNormal({ 0.0f, 1.0f, 0.0f }, rotation);
	const uint32_t billboard = options.mode == Font3DMode::Billboard ? 1u : 0u;

	for (const FontGlyphLayout& glyph : layout.glyphs) {
		FontGlyph3DForGPU data{};
		data.origin = position;
		data.offset = (glyph.leftTop - anchorOffset) * options.worldUnitsPerPixel;
		data.size = glyph.size * options.worldUnitsPerPixel;
		data.uvScale = glyph.uvScale;
		data.uvOffset = glyph.uvOffset;
		data.right = right;
		data.textureIndex = resource.atlasSrvIndex;
		data.up = up;
		data.billboard = billboard;
		data.color = options.color;
		fontDrawer_->AddGlyph(data);
	}
}

GpuParticleWorldHandle Renderer3D::CreateGpuParticleWorld(const GpuParticleWorldDesc& desc) {
	return gpuParticleDrawer_->CreateWorld(desc);
}

bool Renderer3D::RemoveGpuParticleWorld(GpuParticleWorldHandle handle) {
	return gpuParticleDrawer_->RemoveWorld(handle);
}

bool Renderer3D::ClearGpuParticleWorld(GpuParticleWorldHandle handle) {
	return gpuParticleDrawer_->ClearWorld(handle);
}

bool Renderer3D::UpdateGpuParticleWorld(GpuParticleWorldHandle handle, float deltaTime, std::span<const GpuParticleSpawnBatch3D> spawnBatches) {
	return gpuParticleDrawer_->UpdateWorld(handle, deltaTime, spawnBatches);
}

bool Renderer3D::DrawGpuParticleWorld(GpuParticleWorldHandle handle) {
	if (activeRenderPassIndex_ != 0u) {
		throw std::logic_error("GpuParticle3D is not supported in a custom RenderPass.");
	}
	return gpuParticleDrawer_->DrawWorld(handle);
}

GpuParticleStatistics3D Renderer3D::GetGpuParticleStatistics(GpuParticleWorldHandle handle) const {
	return gpuParticleDrawer_->GetStatistics(handle);
}

void Renderer3D::Finalize() {
	renderTargets_.clear();
	if (gpuParticleDrawer_) {
		gpuParticleDrawer_->Finalize();
	}
	gpuParticleDrawer_.reset();
	fontDrawer_.reset();
	particleDrawer_.reset();
	boxDrawer_.reset();
	capsuleDrawer_.reset();
	coneDrawer_.reset();
	cylinderDrawer_.reset();
	groundDrawer_.reset();
	lineDrawer_.reset();
	meshletBoundsDrawer_.reset();
	modelDrawer_.reset();
	planeDrawer_.reset();
	sphereDrawer_.reset();
	sphericalCapDrawer_.reset();
	sphericalShellCapDrawer_.reset();
	triangleDrawer_.reset();
}

void Renderer3D::AddTriangle(const Triangle3D& triangle, const Matrix4x4& worldMatrix, const Material3D& material) {
	Triangle3DForGPU data{};

	data.instance.worldMatrix = worldMatrix;

	data.instance.worldInverseTranspose =
		Math::Transpose(Math::Inverse(data.instance.worldMatrix));

	ApplyMaterial(data.instance, material);

	std::ranges::copy(
		triangle.vertices,
		data.vertexOffsets
	);

	triangleDrawer_->AddTriangle(data);
}

void Renderer3D::AddBox(const Box3D& box, const Matrix4x4& worldMatrix, const Material3D& material) {
	Box3DForGPU data{};

	data.instance.worldMatrix = worldMatrix;

	data.instance.worldInverseTranspose =
		Math::Transpose(Math::Inverse(data.instance.worldMatrix));

	ApplyMaterial(data.instance, material);

	data.halfSize = {
		box.width * 0.5f,
		box.height * 0.5f,
		box.depth * 0.5f
	};

	boxDrawer_->AddBox(data);
}

void Renderer3D::AddCapsule(const Capsule3D& capsule, const Matrix4x4& worldMatrix, const Material3D& material) {
	Capsule3DForGPU data{};

	data.instance.worldMatrix = worldMatrix;

	data.instance.worldInverseTranspose =
		Math::Transpose(Math::Inverse(data.instance.worldMatrix));

	ApplyMaterial(data.instance, material);
	data.radius = capsule.radius;
	data.height = capsule.height;

	capsuleDrawer_->AddCapsule(data);
}

void Renderer3D::AddCone(const Cone3D& cone, const Matrix4x4& worldMatrix, const Material3D& material) {
	Cone3DForGPU data{};

	data.instance.worldMatrix = worldMatrix;

	data.instance.worldInverseTranspose =
		Math::Transpose(Math::Inverse(data.instance.worldMatrix));

	ApplyMaterial(data.instance, material);
	data.radius = cone.radius;
	data.height = cone.height;

	coneDrawer_->AddCone(data);
}

void Renderer3D::AddCylinder(const Cylinder3D& cylinder, const Matrix4x4& worldMatrix, const Material3D& material) {
	Cylinder3DForGPU data{};

	data.instance.worldMatrix = worldMatrix;

	data.instance.worldInverseTranspose =
		Math::Transpose(Math::Inverse(data.instance.worldMatrix));

	ApplyMaterial(data.instance, material);
	data.radius = cylinder.radius;
	data.height = cylinder.height;

	cylinderDrawer_->AddCylinder(data);
}

void Renderer3D::AddLine(const Line3D& line, const Matrix4x4& worldMatrix, const Material3D& material) {
	Line3DForGPU data{};

	data.instance.worldMatrix = worldMatrix;

	data.instance.worldInverseTranspose =
		Math::Transpose(Math::Inverse(data.instance.worldMatrix));

	ApplyMaterial(data.instance, material);

	data.start = line.start;
	data.end = line.end;

	lineDrawer_->AddLine(data);
}

void Renderer3D::AddPlane(const Plane3D& plane, const Matrix4x4& worldMatrix, const Material3D& material) {
	Plane3DForGPU data{};

	data.instance.worldMatrix = worldMatrix;

	data.instance.worldInverseTranspose =
		Math::Transpose(Math::Inverse(data.instance.worldMatrix));

	ApplyMaterial(data.instance, material);

	const float halfWidth = plane.width * 0.5f;
	const float halfHeight = plane.height * 0.5f;

	data.vertexOffsets[0] = { -halfWidth, -halfHeight, 0.0f };
	data.vertexOffsets[1] = { halfWidth, -halfHeight, 0.0f };
	data.vertexOffsets[2] = { -halfWidth,  halfHeight, 0.0f };
	data.vertexOffsets[3] = { halfWidth,  halfHeight, 0.0f };

	planeDrawer_->AddPlane(data);
}

void Renderer3D::AddUIPanel(
	const UIPanel3D& panel,
	const Matrix4x4& worldMatrix,
	const Material3D& material) {
	Plane3DForGPU data{};

	data.instance.worldMatrix = worldMatrix;
	data.instance.worldInverseTranspose =
		Math::Transpose(Math::Inverse(data.instance.worldMatrix));

	ApplyMaterial(data.instance, material);

	const float halfWidth = panel.width * 0.5f;
	const float halfHeight = panel.height * 0.5f;
	data.vertexOffsets[0] = { -halfWidth, -halfHeight, 0.0f };
	data.vertexOffsets[1] = { halfWidth, -halfHeight, 0.0f };
	data.vertexOffsets[2] = { -halfWidth, halfHeight, 0.0f };
	data.vertexOffsets[3] = { halfWidth, halfHeight, 0.0f };

	uiPanelDrawer_->AddPlane(data);
}

void Renderer3D::AddGround(const Ground3D& ground, const Matrix4x4& worldMatrix, const Material3D& material) {
	Ground3DForGPU data{};

	data.instance.worldMatrix = worldMatrix;

	data.instance.worldInverseTranspose =
		Math::Transpose(Math::Inverse(data.instance.worldMatrix));

	ApplyMaterial(data.instance, material);

	const float halfWidth = ground.width * 0.5f;
	const float halfDepth = ground.depth * 0.5f;

	data.vertexOffsets[0] = { -halfWidth, 0.0f, -halfDepth };
	data.vertexOffsets[1] = { -halfWidth, 0.0f,  halfDepth };
	data.vertexOffsets[2] = { halfWidth, 0.0f, -halfDepth };
	data.vertexOffsets[3] = { halfWidth, 0.0f,  halfDepth };

	groundDrawer_->AddGround(data);
}

void Renderer3D::AddSphere(const Sphere3D& sphere, const Matrix4x4& worldMatrix, const Material3D& material) {
	Sphere3DForGPU data{};

	data.instance.worldMatrix = worldMatrix;

	data.instance.worldInverseTranspose =
		Math::Transpose(Math::Inverse(data.instance.worldMatrix));

	ApplyMaterial(data.instance, material);
	data.radius = sphere.radius;

	sphereDrawer_->AddSphere(data);
}

void Renderer3D::AddSphericalCap(const SphericalCap3D& sphericalCap, const Matrix4x4& worldMatrix, const Material3D& material) {
	SphericalCap3DForGPU data{};

	data.instance.worldMatrix = worldMatrix;
	data.instance.worldInverseTranspose =
		Math::Transpose(Math::Inverse(data.instance.worldMatrix));

	ApplyMaterial(data.instance, material);
	data.baseRadius = sphericalCap.baseRadius;
	data.height = sphericalCap.height;

	sphericalCapDrawer_->AddSphericalCap(data);
}

void Renderer3D::AddSphericalShellCap(const SphericalShellCap3D& sphericalShellCap, const Matrix4x4& worldMatrix, const Material3D& material) {
	SphericalShellCap3DForGPU data{};

	data.instance.worldMatrix = worldMatrix;
	data.instance.worldInverseTranspose =
		Math::Transpose(Math::Inverse(data.instance.worldMatrix));

	ApplyMaterial(data.instance, material);
	data.outerRadius = sphericalShellCap.outerRadius;
	data.innerRadius = sphericalShellCap.innerRadius;
	data.height = sphericalShellCap.height;

	sphericalShellCapDrawer_->AddSphericalShellCap(data);
}

void Renderer3D::AddModel(const Model& model, const Matrix4x4& worldMatrix, const Vector4& color, const ModelDrawOptions& options) {
	const uint32_t lightingMaterialId = options.unlit
		? 0u
		: context_.toonLightingSystem.RegisterMaterial(
			options.shadingModel,
			options.toonLighting);

	const float worldMaximumScale = std::max({
		Math::Length(Vector3{ worldMatrix.m[0][0], worldMatrix.m[0][1], worldMatrix.m[0][2] }),
		Math::Length(Vector3{ worldMatrix.m[1][0], worldMatrix.m[1][1], worldMatrix.m[1][2] }),
		Math::Length(Vector3{ worldMatrix.m[2][0], worldMatrix.m[2][1], worldMatrix.m[2][2] }),
		});

	modelDrawer_->AddModel(
		model.resource_,
		nullptr,
		worldMatrix,
		Math::Transpose(Math::Inverse(worldMatrix)),
		color,
		worldMaximumScale,
		Math::Determinant(worldMatrix) < 0.0f ? -1.0f : 1.0f,
		options.debugDraw.showMeshletColors,
		options.enableNormalMap,
		options.normalScale,
		options.metallicScale,
		options.roughnessScale,
		options.occlusionStrength,
		options.unlit,
		lightingMaterialId,
		activeRenderPassIndex_);

	if (!options.debugDraw.showMeshletBoundingSpheres) {
		return;
	}

	for (const ModelMeshResource& mesh : model.resource_->meshes) {
		for (const ModelMeshletBounds& bounds : mesh.meshletBounds) {
			MeshletBounds3DForGPU data{};
			const Vector3 worldCenter = Math::Transform(bounds.center, worldMatrix);
			data.instance.worldMatrix = Math::MakeTranslateMatrix(worldCenter);
			data.instance.worldInverseTranspose =
				Math::Transpose(Math::Inverse(data.instance.worldMatrix));
			data.instance.baseColor = options.debugDraw.meshletBoundingSphereColor;
			data.instance.textureIndex = UINT32_MAX;
			data.instance.normalTextureIndex = UINT32_MAX;
			data.instance.metallicRoughnessTextureIndex = UINT32_MAX;
			data.instance.occlusionTextureIndex = UINT32_MAX;
			data.radius = bounds.radius * worldMaximumScale;
			meshletBoundsDrawer_->AddBounds(data);
		}
	}
}

void Renderer3D::AddModel(
	const Model& model,
	const ModelAnimator& animator,
	const Matrix4x4& worldMatrix,
	const Vector4& color,
	const ModelDrawOptions& options) {
	const uint32_t lightingMaterialId = options.unlit
		? 0u
		: context_.toonLightingSystem.RegisterMaterial(
			options.shadingModel,
			options.toonLighting);
	const float worldMaximumScale = std::max({
		Math::Length(Vector3{ worldMatrix.m[0][0], worldMatrix.m[0][1], worldMatrix.m[0][2] }),
		Math::Length(Vector3{ worldMatrix.m[1][0], worldMatrix.m[1][1], worldMatrix.m[1][2] }),
		Math::Length(Vector3{ worldMatrix.m[2][0], worldMatrix.m[2][1], worldMatrix.m[2][2] }),
		});
	modelDrawer_->AddModel(
		model.resource_, animator.resource_, worldMatrix,
		Math::Transpose(Math::Inverse(worldMatrix)), color, worldMaximumScale,
		Math::Determinant(worldMatrix) < 0.0f ? -1.0f : 1.0f,
		options.debugDraw.showMeshletColors, options.enableNormalMap, options.normalScale,
		options.metallicScale, options.roughnessScale, options.occlusionStrength, options.unlit,
		lightingMaterialId,
		activeRenderPassIndex_);
}

void Renderer3D::ApplyMaterial(InstanceData3D& instance, const Material3D& material) {
	if (material.baseColorTexture.isCubeMap_) {
		throw std::invalid_argument("Material3D baseColorTexture must be a Texture2D.");
	}
	if (material.normalTexture.isCubeMap_) {
		throw std::invalid_argument("Material3D normalTexture must be a Texture2D.");
	}
	if (material.metallicRoughnessTexture.isCubeMap_) {
		throw std::invalid_argument("Material3D metallicRoughnessTexture must be a Texture2D.");
	}
	if (material.occlusionTexture.isCubeMap_) {
		throw std::invalid_argument("Material3D occlusionTexture must be a Texture2D.");
	}
	context_.directX.KeepAliveForCurrentFrame(material.baseColorTexture.renderTarget_);
	context_.directX.KeepAliveForCurrentFrame(material.normalTexture.renderTarget_);
	context_.directX.KeepAliveForCurrentFrame(material.metallicRoughnessTexture.renderTarget_);
	context_.directX.KeepAliveForCurrentFrame(material.occlusionTexture.renderTarget_);

	instance.baseColor = material.color;
	instance.textureIndex = material.baseColorTexture.srvIndex_;
	instance.normalTextureIndex = material.normalTexture.srvIndex_;
	instance.normalScale = material.normalScale;
	instance.metallicRoughnessTextureIndex = material.metallicRoughnessTexture.srvIndex_;
	instance.occlusionTextureIndex = material.occlusionTexture.srvIndex_;
	instance.metallic = std::clamp(material.metallic, 0.0f, 1.0f);
	instance.roughness = std::clamp(material.roughness, 0.0f, 1.0f);
	instance.occlusionStrength = std::clamp(material.occlusionStrength, 0.0f, 1.0f);
	instance.materialFlags = material.unlit ? kMaterialUnlit : 0;
	instance.lightingMaterialId = material.unlit
		? 0u
		: context_.toonLightingSystem.RegisterMaterial(
			material.shadingModel,
			material.toonLighting);
	instance.uvScale = material.uvScale;
	instance.uvOffset = material.uvOffset;
}
