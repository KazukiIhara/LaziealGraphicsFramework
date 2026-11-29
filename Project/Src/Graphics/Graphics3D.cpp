#include "LGF/Graphics/Graphics3D.h"

#include <cassert>
#include <stdexcept>

#include "Graphics3DInternal.h"
#include "Graphics/DirectX/Core/DirectXCore.h"
#include "Graphics/Camera/System/Camera3DSystem.h"
#include "Graphics/Light/System/DirectionalLightSystem.h"
#include "Graphics/Light/System/PointLightSystem.h"
#include "Graphics/Light/System/ToonLightingSystem.h"
#include "Graphics/Skybox/System/SkyboxSystem.h"
#include "Graphics/PostProcess/System/PostProcessSystem.h"
#include "Graphics/Renderer/Renderer3D.h"
#include "LGF/Graphics/Model.h"
#include "LGF/Graphics/Font3D.h"
#include "LGF/Graphics/Skybox.h"
#include "LGF/Graphics/SphericalCap3D.h"
#include "LGF/Graphics/SphericalShellCap3D.h"
#include "LGF/Graphics/UIPanel3D.h"
#include "LGF/Graphics/RenderTargetTexture.h"
#include "LGF/Graphics/PostProcess.h"

namespace {
	LGF::DirectXCore* g_directX = nullptr;
	LGF::Camera3DSystem* g_camera3DSystem = nullptr;
	LGF::DirectionalLightSystem* g_directionalLightSystem = nullptr;
	LGF::PointLightSystem* g_pointLightSystem = nullptr;
	LGF::ToonLightingSystem* g_toonLightingSystem = nullptr;
	LGF::SkyboxSystem* g_skyboxSystem = nullptr;
	LGF::PostProcessSystem* g_postProcessSystem = nullptr;
	LGF::Renderer3D* g_renderer3D = nullptr;
}

void LGF::Graphics3D::Internal::SetCamera3DSystem(Camera3DSystem* cameraSystem) {
	assert(cameraSystem != nullptr);
	g_camera3DSystem = cameraSystem;
}

void LGF::Graphics3D::Internal::ResetCamera3DSystem() {
	g_camera3DSystem = nullptr;
}

void LGF::Graphics3D::Internal::SetDirectXCore(DirectXCore* directX) {
	assert(directX != nullptr);
	g_directX = directX;
}

void LGF::Graphics3D::Internal::ResetDirectXCore() {
	g_directX = nullptr;
}

void LGF::Graphics3D::Internal::SetDirectionalLightSystem(DirectionalLightSystem* lightSystem) {
	assert(lightSystem != nullptr);
	g_directionalLightSystem = lightSystem;
}

void LGF::Graphics3D::Internal::ResetDirectionalLightSystem() {
	g_directionalLightSystem = nullptr;
}

void LGF::Graphics3D::Internal::SetPointLightSystem(PointLightSystem* lightSystem) {
	assert(lightSystem != nullptr);
	g_pointLightSystem = lightSystem;
}

void LGF::Graphics3D::Internal::ResetPointLightSystem() {
	g_pointLightSystem = nullptr;
}

void LGF::Graphics3D::Internal::SetToonLightingSystem(ToonLightingSystem* lightingSystem) {
	assert(lightingSystem != nullptr);
	g_toonLightingSystem = lightingSystem;
}

void LGF::Graphics3D::Internal::ResetToonLightingSystem() {
	g_toonLightingSystem = nullptr;
}

void LGF::Graphics3D::Internal::SetSkyboxSystem(SkyboxSystem* skyboxSystem) {
	assert(skyboxSystem != nullptr);
	g_skyboxSystem = skyboxSystem;
}

void LGF::Graphics3D::Internal::ResetSkyboxSystem() {
	g_skyboxSystem = nullptr;
}

void LGF::Graphics3D::Internal::SetPostProcessSystem(PostProcessSystem* postProcessSystem) {
	assert(postProcessSystem != nullptr);
	g_postProcessSystem = postProcessSystem;
}

void LGF::Graphics3D::Internal::ResetPostProcessSystem() {
	g_postProcessSystem = nullptr;
}

void LGF::Graphics3D::Internal::SetRenderer3D(Renderer3D* renderer) {
	assert(renderer != nullptr);
	g_renderer3D = renderer;
}

void LGF::Graphics3D::Internal::ResetRenderer3D() {
	g_renderer3D = nullptr;
}

std::shared_ptr<LGF::RenderPassTargetResource> LGF::Graphics3D::Internal::CreateRenderTarget(
	const RenderTargetTextureDesc& desc,
	Texture& texture) {
	if (!g_renderer3D) {
		throw std::runtime_error("RenderTargetTexture must be created after framework initialization.");
	}
	return g_renderer3D->CreateRenderTarget(desc, texture);
}

void LGF::Graphics3D::BeginRenderPass(RenderTargetTexture& renderTarget) {
	BeginRenderPass(renderTarget, RenderPassSettings{});
}

void LGF::Graphics3D::BeginRenderPass(RenderTargetTexture& renderTarget, const Camera3D& camera) {
	BeginRenderPass(renderTarget, RenderPassSettings{ .camera = &camera });
}

void LGF::Graphics3D::BeginRenderPass(RenderTargetTexture& renderTarget, const RenderPassSettings& settings) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->BeginRenderPass(renderTarget, settings);
}

void LGF::Graphics3D::EndRenderPass() {
	assert(g_renderer3D != nullptr);
	g_renderer3D->EndRenderPass();
}

void LGF::Graphics3D::Internal::DrawFont(
	const Font3D& font,
	std::string_view text,
	const Vector3& position,
	const Font3DDrawOptions& options) {

	assert(g_renderer3D != nullptr);
	g_renderer3D->AddFont(font, text, position, options);
}

void LGF::Graphics3D::DrawBillboard(const Billboard3D& billboard, const Vector4& color, const Texture& texture) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddBillboard(billboard, color, texture);
}

LGF::GpuParticleWorldHandle LGF::Graphics3D::CreateGpuParticleWorld(const GpuParticleWorldDesc& desc) {
	assert(g_renderer3D != nullptr);
	return g_renderer3D->CreateGpuParticleWorld(desc);
}

bool LGF::Graphics3D::RemoveGpuParticleWorld(GpuParticleWorldHandle handle) {
	return g_renderer3D && g_renderer3D->RemoveGpuParticleWorld(handle);
}

bool LGF::Graphics3D::ClearGpuParticleWorld(GpuParticleWorldHandle handle) {
	return g_renderer3D && g_renderer3D->ClearGpuParticleWorld(handle);
}

bool LGF::Graphics3D::UpdateGpuParticleWorld(GpuParticleWorldHandle handle, float deltaTime, std::span<const GpuParticleSpawnBatch3D> spawnBatches) {
	return g_renderer3D && g_renderer3D->UpdateGpuParticleWorld(handle, deltaTime, spawnBatches);
}

bool LGF::Graphics3D::DrawGpuParticleWorld(GpuParticleWorldHandle handle) {
	return g_renderer3D && g_renderer3D->DrawGpuParticleWorld(handle);
}

LGF::GpuParticleStatistics3D LGF::Graphics3D::GetGpuParticleStatistics(GpuParticleWorldHandle handle) {
	return g_renderer3D ? g_renderer3D->GetGpuParticleStatistics(handle) : GpuParticleStatistics3D{};
}

uint32_t LGF::Graphics3D::GetWindowWidth() {
	assert(g_directX != nullptr);
	return g_directX->GetRenderWidth();
}

uint32_t LGF::Graphics3D::GetWindowHeight() {
	assert(g_directX != nullptr);
	return g_directX->GetRenderHeight();
}

void LGF::Graphics3D::SetCamera(const Camera3D& camera) {
	assert(g_camera3DSystem != nullptr);
	g_camera3DSystem->SetCamera(camera);
}

void LGF::Graphics3D::SetCullingCamera(const Camera3D& camera) {
	assert(g_camera3DSystem != nullptr);
	g_camera3DSystem->SetCullingCamera(camera);
}

void LGF::Graphics3D::SetShadowCamera(const Camera3D& camera) {
	assert(g_camera3DSystem != nullptr);
	g_camera3DSystem->SetShadowCamera(camera);
}

void LGF::Graphics3D::SetDirectionalLight(const DirectionalLight& light) {
	assert(g_directionalLightSystem != nullptr);
	g_directionalLightSystem->SetLight(light);
}

void LGF::Graphics3D::SetPointLight(const PointLight& light) {
	if (!TrySetPointLight(light)) {
		throw std::runtime_error("Too many point lights were submitted in one frame.");
	}
}

bool LGF::Graphics3D::TrySetPointLight(const PointLight& light) {
	assert(g_pointLightSystem != nullptr);
	return g_pointLightSystem->TrySetLight(light);
}

void LGF::Graphics3D::SetToonLighting(const ToonLighting& lighting) {
	assert(g_toonLightingSystem != nullptr);
	g_toonLightingSystem->SetLighting(lighting);
}

void LGF::Graphics3D::SetSkybox(const Skybox& skybox) {
	assert(g_skyboxSystem != nullptr);
	g_skyboxSystem->SetSkybox(skybox);
}

void LGF::Graphics3D::SetLinearFog(const LinearFogSettings& fog) {
	assert(g_directX != nullptr);
	g_directX->SetLinearFog(fog);
}

void LGF::Graphics3D::SetExposure(float exposureEV) {
	assert(g_directX != nullptr);
	g_directX->SetExposure(exposureEV);
	if (g_postProcessSystem) {
		g_postProcessSystem->SetExposure(exposureEV);
	}
}

LGF::PostProcessProfileHandle LGF::Graphics3D::CreatePostProcessProfile(const std::filesystem::path& filePath) {
	return g_postProcessSystem ? g_postProcessSystem->CreateProfile(filePath) : PostProcessProfileHandle{};
}

bool LGF::Graphics3D::RemovePostProcessProfile(PostProcessProfileHandle handle) {
	return g_postProcessSystem && g_postProcessSystem->RemoveProfile(handle);
}

bool LGF::Graphics3D::IsValid(PostProcessProfileHandle handle) {
	return g_postProcessSystem && g_postProcessSystem->IsValid(handle);
}

bool LGF::Graphics3D::SetPostProcessProfile(PostProcessProfileHandle handle) {
	return g_postProcessSystem && g_postProcessSystem->SetActiveProfile(handle);
}

void LGF::Graphics3D::ResetPostProcessProfile() {
	if (g_postProcessSystem) {
		g_postProcessSystem->ResetActiveProfile();
	}
}

bool LGF::Graphics3D::SetPostProcessEffectEnabled(PostProcessProfileHandle handle, std::string_view effectId, bool enabled) {
	return g_postProcessSystem && g_postProcessSystem->SetEffectEnabled(handle, effectId, enabled);
}

bool LGF::Graphics3D::SetPostProcessParameter(PostProcessProfileHandle handle, std::string_view effectId, std::string_view parameterName, float value) {
	return g_postProcessSystem && g_postProcessSystem->SetParameter(handle, effectId, parameterName, value);
}

bool LGF::Graphics3D::SetPostProcessParameter(PostProcessProfileHandle handle, std::string_view effectId, std::string_view parameterName, const Vector2& value) {
	return g_postProcessSystem && g_postProcessSystem->SetParameter(handle, effectId, parameterName, value);
}

bool LGF::Graphics3D::SetPostProcessParameter(PostProcessProfileHandle handle, std::string_view effectId, std::string_view parameterName, const Vector3& value) {
	return g_postProcessSystem && g_postProcessSystem->SetParameter(handle, effectId, parameterName, value);
}

bool LGF::Graphics3D::SetPostProcessParameter(PostProcessProfileHandle handle, std::string_view effectId, std::string_view parameterName, const Vector4& value) {
	return g_postProcessSystem && g_postProcessSystem->SetParameter(handle, effectId, parameterName, value);
}

bool LGF::Graphics3D::SetToneMappingParameter(PostProcessProfileHandle handle, std::string_view parameterName, float value) {
	return g_postProcessSystem && g_postProcessSystem->SetToneMappingParameter(handle, parameterName, value);
}

bool LGF::Graphics3D::SetToneMappingParameter(PostProcessProfileHandle handle, std::string_view parameterName, const Vector2& value) {
	return g_postProcessSystem && g_postProcessSystem->SetToneMappingParameter(handle, parameterName, value);
}

bool LGF::Graphics3D::SetToneMappingParameter(PostProcessProfileHandle handle, std::string_view parameterName, const Vector3& value) {
	return g_postProcessSystem && g_postProcessSystem->SetToneMappingParameter(handle, parameterName, value);
}

bool LGF::Graphics3D::SetToneMappingParameter(PostProcessProfileHandle handle, std::string_view parameterName, const Vector4& value) {
	return g_postProcessSystem && g_postProcessSystem->SetToneMappingParameter(handle, parameterName, value);
}

bool LGF::Graphics3D::ClearPostProcessParameterOverride(PostProcessProfileHandle handle, std::string_view effectId, std::string_view parameterName) {
	return g_postProcessSystem && g_postProcessSystem->ClearParameterOverride(handle, effectId, parameterName);
}

bool LGF::Graphics3D::ClearToneMappingParameterOverride(PostProcessProfileHandle handle, std::string_view parameterName) {
	return g_postProcessSystem && g_postProcessSystem->ClearToneMappingParameterOverride(handle, parameterName);
}

bool LGF::Graphics3D::ClearPostProcessOverrides(PostProcessProfileHandle handle) {
	return g_postProcessSystem && g_postProcessSystem->ClearOverrides(handle);
}

void LGF::Graphics3D::Draw(const Triangle3D& triangle, const Matrix4x4& worldMatrix, const Vector4& color) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddTriangle(
		triangle,
		worldMatrix,
		Material3D{ .color = color }
	);
}

void LGF::Graphics3D::Draw(const Box3D& box, const Matrix4x4& worldMatrix, const Vector4& color) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddBox(
		box,
		worldMatrix,
		Material3D{ .color = color }
	);
}

void LGF::Graphics3D::Draw(const Capsule3D& capsule, const Matrix4x4& worldMatrix, const Vector4& color) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddCapsule(
		capsule,
		worldMatrix,
		Material3D{ .color = color }
	);
}

void LGF::Graphics3D::Draw(const Cone3D& cone, const Matrix4x4& worldMatrix, const Vector4& color) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddCone(
		cone,
		worldMatrix,
		Material3D{ .color = color }
	);
}

void LGF::Graphics3D::Draw(const Cylinder3D& cylinder, const Matrix4x4& worldMatrix, const Vector4& color) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddCylinder(
		cylinder,
		worldMatrix,
		Material3D{ .color = color }
	);
}

void LGF::Graphics3D::Draw(const Line3D& line, const Matrix4x4& worldMatrix, const Vector4& color) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddLine(
		line,
		worldMatrix,
		Material3D{ .color = color, .unlit = true }
	);
}

void LGF::Graphics3D::Draw(const Plane3D& plane, const Matrix4x4& worldMatrix, const Vector4& color) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddPlane(
		plane,
		worldMatrix,
		Material3D{ .color = color }
	);
}

void LGF::Graphics3D::Draw(const UIPanel3D& panel, const Matrix4x4& worldMatrix, const Vector4& color) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddUIPanel(
		panel,
		worldMatrix,
		Material3D{
			.color = color,
			.unlit = true,
		}
		);
}

void LGF::Graphics3D::Draw(const Ground3D& ground, const Matrix4x4& worldMatrix, const Vector4& color) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddGround(
		ground,
		worldMatrix,
		Material3D{ .color = color }
	);
}

void LGF::Graphics3D::Draw(const Sphere3D& sphere, const Matrix4x4& worldMatrix, const Vector4& color) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddSphere(
		sphere,
		worldMatrix,
		Material3D{ .color = color }
	);
}

void LGF::Graphics3D::Draw(const SphericalCap3D& sphericalCap, const Matrix4x4& worldMatrix, const Vector4& color) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddSphericalCap(
		sphericalCap,
		worldMatrix,
		Material3D{ .color = color }
	);
}

void LGF::Graphics3D::Draw(const SphericalShellCap3D& sphericalShellCap, const Matrix4x4& worldMatrix, const Vector4& color) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddSphericalShellCap(
		sphericalShellCap,
		worldMatrix,
		Material3D{ .color = color }
	);
}

void LGF::Graphics3D::Draw(const Model& model, const Matrix4x4& worldMatrix, const Vector4& color, const ModelDrawOptions& options) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddModel(model, worldMatrix, color, options);
}

void LGF::Graphics3D::Draw(const Model& model, const ModelAnimator& animator, const Matrix4x4& worldMatrix, const Vector4& color, const ModelDrawOptions& options) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddModel(model, animator, worldMatrix, color, options);
}

void LGF::Graphics3D::Draw(const Triangle3D& shape, const Matrix4x4& worldMatrix, const Material3D& material) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddTriangle(shape, worldMatrix, material);
}

void LGF::Graphics3D::Draw(const Box3D& shape, const Matrix4x4& worldMatrix, const Material3D& material) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddBox(shape, worldMatrix, material);
}

void LGF::Graphics3D::Draw(const Capsule3D& shape, const Matrix4x4& worldMatrix, const Material3D& material) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddCapsule(shape, worldMatrix, material);
}

void LGF::Graphics3D::Draw(const Cone3D& shape, const Matrix4x4& worldMatrix, const Material3D& material) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddCone(shape, worldMatrix, material);
}

void LGF::Graphics3D::Draw(const Cylinder3D& shape, const Matrix4x4& worldMatrix, const Material3D& material) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddCylinder(shape, worldMatrix, material);
}

void LGF::Graphics3D::Draw(const Line3D& shape, const Matrix4x4& worldMatrix, const Material3D& material) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddLine(shape, worldMatrix, material);
}

void LGF::Graphics3D::Draw(const Plane3D& shape, const Matrix4x4& worldMatrix, const Material3D& material) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddPlane(shape, worldMatrix, material);
}

void LGF::Graphics3D::Draw(const Ground3D& shape, const Matrix4x4& worldMatrix, const Material3D& material) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddGround(shape, worldMatrix, material);
}

void LGF::Graphics3D::Draw(const Sphere3D& shape, const Matrix4x4& worldMatrix, const Material3D& material) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddSphere(shape, worldMatrix, material);
}

void LGF::Graphics3D::Draw(const SphericalCap3D& shape, const Matrix4x4& worldMatrix, const Material3D& material) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddSphericalCap(shape, worldMatrix, material);
}

void LGF::Graphics3D::Draw(const SphericalShellCap3D& shape, const Matrix4x4& worldMatrix, const Material3D& material) {
	assert(g_renderer3D != nullptr);
	g_renderer3D->AddSphericalShellCap(shape, worldMatrix, material);
}
