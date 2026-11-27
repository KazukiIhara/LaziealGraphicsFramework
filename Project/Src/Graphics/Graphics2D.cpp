#include "LGF/Graphics/Graphics2D.h"

#include <cassert>

#include "Graphics2DInternal.h"
#include "Graphics/Camera/System/Camera2DSystem.h"
#include "Graphics/DirectX/Core/DirectXCore.h"
#include "Graphics/Renderer/Renderer2D.h"
#include "LGF/Graphics/Material.h"
#include "LGF/Graphics/Font2D.h"
#include "LGF/Graphics/Rect2D.h"
#include "LGF/Graphics/SceneTransition.h"
#include "LGF/Graphics/Sprite.h"

namespace {

	LGF::DirectXCore* g_directX = nullptr;
	LGF::Camera2DSystem* g_camera2DSystem = nullptr;
	LGF::Renderer2D* g_renderer2D = nullptr;
}

void LGF::Graphics2D::Internal::SetDirectXCore(DirectXCore* directX) {
	assert(directX != nullptr);
	g_directX = directX;
}

void LGF::Graphics2D::Internal::ResetDirectXCore() {
	g_directX = nullptr;
}

void LGF::Graphics2D::Internal::SetCamera2DSystem(Camera2DSystem* cameraSystem) {
	assert(cameraSystem != nullptr);
	g_camera2DSystem = cameraSystem;
}

void LGF::Graphics2D::Internal::ResetCamera2DSystem() {
	g_camera2DSystem = nullptr;
}

void LGF::Graphics2D::Internal::SetRenderer2D(Renderer2D* renderer) {
	assert(renderer != nullptr);
	g_renderer2D = renderer;
}

void LGF::Graphics2D::Internal::ResetRenderer2D() {
	g_renderer2D = nullptr;
}

void LGF::Graphics2D::Internal::DrawFont(
	const Font2D& font,
	std::string_view text,
	const Vector2& position,
	const Font2DDrawOptions& options) {

	assert(g_renderer2D != nullptr);
	g_renderer2D->AddText(font, text, position, options);
}

uint32_t LGF::Graphics2D::GetWindowWidth() {
	assert(g_directX != nullptr);
	return g_directX->GetRenderWidth();
}

uint32_t LGF::Graphics2D::GetWindowHeight() {
	assert(g_directX != nullptr);
	return g_directX->GetRenderHeight();
}

void LGF::Graphics2D::SetCamera(const Camera2D& camera) {
	assert(g_camera2DSystem != nullptr);
	g_camera2DSystem->SetCamera(camera);
}

bool LGF::Graphics2D::SetDrawingViewport(const Rect2D& viewport, const Vector2& logicalSize) {
	assert(g_renderer2D != nullptr);
	return g_renderer2D->SetDrawingViewport(viewport, logicalSize);
}

void LGF::Graphics2D::Draw(const Triangle2D& triangle, const Vector4& color) {
	Draw(triangle, Material2D{ .color = color });
}

void LGF::Graphics2D::Draw(const Triangle2D& triangle, const Material2D& material) {
	assert(g_renderer2D != nullptr);
	g_renderer2D->AddTriangle(triangle, material);
}

void LGF::Graphics2D::Draw(const Rect2D& rect, const Vector4& color) {
	Draw(rect, Material2D{ .color = color });
}

void LGF::Graphics2D::Draw(const Rect2D& rect, const Material2D& material) {
	assert(g_renderer2D != nullptr);
	g_renderer2D->AddRect(rect, material);
}

void LGF::Graphics2D::Draw(const Circle2D& circle, const Vector4& color) {
	Draw(circle, Material2D{ .color = color });
}

void LGF::Graphics2D::Draw(const Circle2D& circle, const Material2D& material) {
	assert(g_renderer2D != nullptr);
	g_renderer2D->AddCircle(circle, material);
}

void LGF::Graphics2D::Draw(const Line2D& line, const Vector4& color) {
	Draw(line, Material2D{ .color = color });
}

void LGF::Graphics2D::Draw(const Line2D& line, const Material2D& material) {
	assert(g_renderer2D != nullptr);
	g_renderer2D->AddLine(line, material);
}

void LGF::Graphics2D::Draw(const RoundRect2D& roundRect, const Vector4& color) {
	Draw(roundRect, Material2D{ .color = color });
}

void LGF::Graphics2D::Draw(const RoundRect2D& roundRect, const Material2D& material) {
	assert(g_renderer2D != nullptr);
	g_renderer2D->AddRoundRect(roundRect, material);
}

void LGF::Graphics2D::Draw(const Sprite& sprite, const Vector4& color) {
	assert(g_renderer2D != nullptr);
	g_renderer2D->AddRect(
		Rect2D{ sprite.leftTop, sprite.size },
		Material2D{
			.color = color,
			.baseColorTexture = sprite.texture,
			.uvScale = sprite.uvScale,
			.uvOffset = sprite.uvOffset,
		},
		sprite.rotation,
		sprite.pivot);
}

bool LGF::Graphics2D::DrawSceneTransition(const SceneTransitionDrawDesc& desc) {
	assert(g_renderer2D != nullptr);
	return g_renderer2D->AddSceneTransition(desc);
}
