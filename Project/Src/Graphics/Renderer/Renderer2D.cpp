#include "Renderer2D.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <cstring>
#include <stdexcept>

#include "Graphics/Drawer/IDrawer.h"
#include "Graphics/Drawer/2D/Primitive/Circle/CircleDrawer2D.h"
#include "Graphics/Drawer/2D/Primitive/Rect/RectDrawer2D.h"
#include "Graphics/Drawer/2D/Primitive/RoundRect/RoundRectDrawer2D.h"
#include "Graphics/Drawer/2D/Primitive/Triangle/TriangleDrawer2D.h"
#include "Graphics/Font/FontResource.h"
#include "Graphics/Font/FontLayout.h"
#include "Graphics/Pipeline/Manager/PipelineManager.h"
#include "Graphics/Pipeline/Pipeline.h"
#include "Graphics/DirectX/Core/DirectXCore.h"
#include "LGF/Graphics/Circle2D.h"
#include "LGF/Graphics/Graphics2D.h"
#include "LGF/Graphics/Font2D.h"
#include "LGF/Graphics/Line2D.h"
#include "LGF/Graphics/Material.h"
#include "LGF/Graphics/Rect2D.h"
#include "LGF/Graphics/RoundRect2D.h"
#include "LGF/Graphics/Triangle2D.h"
#include "LGF/Math/Functions/MatrixMath.h"
#include "LGF/Math/Functions/TransformMath.h"

using namespace LGF;

namespace {
	constexpr size_t kConstantBufferAlignment = 256u;
	constexpr char kSceneTransitionParameterName[] = "SceneTransitionParameters";

	struct SceneTransitionParametersForGPU {
		Vector4 color{};
		std::array<Vector4, kSceneTransitionParameterCount> parameters{};
		Vector4 context{};
		Vector4 screen{};
	};
	static_assert(sizeof(SceneTransitionParametersForGPU) == 112u);

}

Renderer2D::Renderer2D(Graphics2DContext context) :
	context_(context) {
}

Renderer2D::~Renderer2D() = default;

bool Renderer2D::Initialize() {
	// 描画クラスを作成
	triangleDrawer_ = std::make_unique<TriangleDrawer2D>(context_);
	triangleDrawer_->Initialize();
	rectDrawer_ = std::make_unique<RectDrawer2D>(context_);
	rectDrawer_->Initialize();
	circleDrawer_ = std::make_unique<CircleDrawer2D>(context_);
	circleDrawer_->Initialize();
	roundRectDrawer_ = std::make_unique<RoundRectDrawer2D>(context_);
	roundRectDrawer_->Initialize();

	// フレーム処理の対象を登録
	drawerList_.push_back(triangleDrawer_.get());
	drawerList_.push_back(rectDrawer_.get());
	drawerList_.push_back(circleDrawer_.get());
	drawerList_.push_back(roundRectDrawer_.get());

	return sceneTransitionResources_.Initialize(
		*context_.directX.GetResourceFactory(),
		kConstantBufferAlignment);
}

void Renderer2D::BeginFrame() {
	hasSceneTransition_ = false;
	hasViewport_ = false;
	for (const auto& drawer : drawerList_) {
		drawer->BeginFrame();
	}
}

void Renderer2D::EndFrame() {
	if (hasViewport_) {
		const auto& [origin, size] = viewport_;
		const D3D12_VIEWPORT viewport{ origin.x, origin.y, size.x, size.y, 0.0f, 1.0f };
		const D3D12_RECT scissor{
			static_cast<LONG>(std::ceil(origin.x)),
			static_cast<LONG>(std::ceil(origin.y)),
			static_cast<LONG>(std::floor(origin.x + size.x)),
			static_cast<LONG>(std::floor(origin.y + size.y)),
		};
		auto* commandList = context_.directX.GetCommandList();
		commandList->RSSetViewports(1u, &viewport);
		commandList->RSSetScissorRects(1u, &scissor);
	}
	for (const auto& drawer : drawerList_) {
		drawer->EndFrame();
	}
	if (hasViewport_) {
		context_.directX.SetViewportAndScissor(Graphics2D::GetWindowWidth(), Graphics2D::GetWindowHeight());
	}
	DrawSceneTransition();
}

bool Renderer2D::SetDrawingViewport(const Rect2D& viewport, const Vector2& logicalSize) {
	const auto& [origin, size] = viewport;
	if (!(origin.x >= 0.0f && origin.y >= 0.0f && size.x >= 2.0f && size.y >= 2.0f &&
		origin.x + size.x <= static_cast<float>(Graphics2D::GetWindowWidth()) &&
		origin.y + size.y <= static_cast<float>(Graphics2D::GetWindowHeight()) &&
		logicalSize.x > 0.0f && logicalSize.y > 0.0f &&
		std::isfinite(logicalSize.x) && std::isfinite(logicalSize.y))) {
		return false;
	}
	viewport_ = viewport;
	logicalSize_ = logicalSize;
	hasViewport_ = true;
	return true;
}

Vector2 Renderer2D::GetDrawingSize() const {
	if (hasViewport_) {
		return logicalSize_;
	}
	return {
		static_cast<float>(Graphics2D::GetWindowWidth()),
		static_cast<float>(Graphics2D::GetWindowHeight()),
	};
}

Vector2 Renderer2D::ScreenToClipSpace(const Vector2& screenPosition) const {
	const Vector2 size = GetDrawingSize();
	return {
		(screenPosition.x / size.x) * 2.0f - 1.0f,
		1.0f - (screenPosition.y / size.y) * 2.0f,
	};
}

void Renderer2D::Finalize() {
	triangleDrawer_.reset();
	rectDrawer_.reset();
	circleDrawer_.reset();
	roundRectDrawer_.reset();
	sceneTransitionResources_.Finalize();
}

void Renderer2D::AddTriangle(const Triangle2D& triangle, const Material2D& material) {
	Triangle2DForGPU data{};

	ApplyMaterial(data.instance, material);

	for (uint32_t i = 0; i < triangle.vertices.size(); ++i) {
		data.vertexOffsets[i] = ScreenToClipSpace(triangle.vertices[i]);
	}

	triangleDrawer_->AddTriangle(data);
}

void Renderer2D::AddRect(const Rect2D& rect, const Material2D& material, float rotation, const Vector2& pivot) {
	Rect2DForGPU data{};

	ApplyMaterial(data.instance, material);

	const Vector2 leftTop = rect.leftTop;
	const Vector2 rightTop = { rect.leftTop.x + rect.size.x, rect.leftTop.y };
	const Vector2 leftBottom = { rect.leftTop.x, rect.leftTop.y + rect.size.y };
	const Vector2 rightBottom = { rect.leftTop.x + rect.size.x, rect.leftTop.y + rect.size.y };

	std::array vertices{ leftTop, rightTop, leftBottom, rightBottom };
	if (rotation != 0.0f) {
		const Vector2 center = leftTop + rect.size * pivot;
		const Matrix3x3 matrix = Math::MakeRotateMatrix(rotation);
		for (Vector2& vertex : vertices) {
			vertex = center + Math::Transform(vertex - center, matrix);
		}
	}
	for (std::size_t index = 0u; index < vertices.size(); ++index) {
		data.vertices[index] = ScreenToClipSpace(vertices[index]);
	}

	rectDrawer_->AddRect(data);
}

void Renderer2D::AddCircle(const Circle2D& circle, const Material2D& material) {
	Circle2DForGPU data{};

	const auto [width, height] = GetDrawingSize();

	ApplyMaterial(data.instance, material);
	data.center = ScreenToClipSpace(circle.center);
	data.radius = {
		(circle.radius / width) * 2.0f,
		(circle.radius / height) * 2.0f
	};

	circleDrawer_->AddCircle(data);
}

void Renderer2D::AddLine(const Line2D& line, const Material2D& material) {
	if (line.thickness <= 0.0f) {
		return;
	}

	const Vector2 direction = line.end - line.start;
	const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
	if (length <= 0.0f) {
		return;
	}

	const float halfThickness = line.thickness * 0.5f;
	const Vector2 normal = {
		-direction.y / length * halfThickness,
		direction.x / length * halfThickness
	};

	Rect2DForGPU data{};

	ApplyMaterial(data.instance, material);
	data.vertices[0] = ScreenToClipSpace(line.start - normal);
	data.vertices[1] = ScreenToClipSpace(line.start + normal);
	data.vertices[2] = ScreenToClipSpace(line.end - normal);
	data.vertices[3] = ScreenToClipSpace(line.end + normal);

	rectDrawer_->AddRect(data);
}

void Renderer2D::AddRoundRect(const RoundRect2D& roundRect, const Material2D& material) {
	if (roundRect.size.x <= 0.0f || roundRect.size.y <= 0.0f) {
		return;
	}

	const auto [width, height] = GetDrawingSize();
	const float maximumRadius = std::min(roundRect.size.x, roundRect.size.y) * 0.5f;
	const float radius = std::clamp(roundRect.radius, 0.0f, maximumRadius);

	RoundRect2DForGPU data{};

	ApplyMaterial(data.instance, material);
	data.leftTop = ScreenToClipSpace(roundRect.leftTop);
	data.rightBottom = ScreenToClipSpace(roundRect.leftTop + roundRect.size);
	data.radius = {
		(radius / width) * 2.0f,
		(radius / height) * 2.0f
	};

	roundRectDrawer_->AddRoundRect(data);
}

void Renderer2D::AddText(
	const Font2D& font,
	std::string_view text,
	const Vector2& position,
	const Font2DDrawOptions& options) {

	if (!font.resource_ || font.resource_->atlasSrvIndex == UINT32_MAX) {
		throw std::invalid_argument("Font resource is not ready for drawing.");
	}

	const FontResource& resource = *font.resource_;
	const FontTextLayout layout = BuildFontTextLayout(resource, text);
	const Vector2 anchorOffset = layout.size * options.anchor;
	for (const FontGlyphLayout& glyph : layout.glyphs) {
		const Vector2 glyphLeftTop = position + glyph.leftTop - anchorOffset;
		Rect2DForGPU data{};
		data.instance.baseColor = options.color;
		data.instance.textureIndex = resource.atlasSrvIndex;
		data.instance.uvScale = glyph.uvScale;
		data.instance.uvOffset = glyph.uvOffset;
		data.vertices[0] = ScreenToClipSpace(glyphLeftTop);
		data.vertices[1] = ScreenToClipSpace({ glyphLeftTop.x + glyph.size.x, glyphLeftTop.y });
		data.vertices[2] = ScreenToClipSpace({ glyphLeftTop.x, glyphLeftTop.y + glyph.size.y });
		data.vertices[3] = ScreenToClipSpace(glyphLeftTop + glyph.size);
		rectDrawer_->AddRect(data);
	}
}

bool Renderer2D::AddSceneTransition(const SceneTransitionDrawDesc& desc) {
	Pipeline* pipeline = desc.pipeline.empty()
		? nullptr
		: context_.pipelineMgr.GetPipeline(desc.pipeline);
	if (!pipeline || !pipeline->IsValid() ||
		!pipeline->FindRootIndex(kSceneTransitionParameterName)) {
		return false;
	}
	sceneTransition_ = desc;
	hasSceneTransition_ = true;
	return true;
}

void Renderer2D::DrawSceneTransition() {
	if (!hasSceneTransition_) {
		return;
	}

	Pipeline* pipeline = context_.pipelineMgr.GetPipeline(sceneTransition_.pipeline);
	if (!pipeline || !pipeline->IsValid()) {
		return;
	}

	const uint32_t frameIndex = context_.directX.GetCurrentFrameContextIndex();
	const float screenWidth = static_cast<float>(context_.directX.GetRenderWidth());
	const float screenHeight = static_cast<float>(context_.directX.GetRenderHeight());
	const SceneTransitionParametersForGPU parameters{
		.color = sceneTransition_.color,
		.parameters = sceneTransition_.parameters,
		.context = {
			std::clamp(sceneTransition_.progress, 0.0f, 1.0f),
			std::clamp(sceneTransition_.phaseProgress, 0.0f, 1.0f),
			std::clamp(sceneTransition_.opacity, 0.0f, 1.0f),
			sceneTransition_.phase,
		},
		.screen = {
			screenWidth,
			screenHeight,
			screenWidth > 0.0f ? 1.0f / screenWidth : 0.0f,
			screenHeight > 0.0f ? 1.0f / screenHeight : 0.0f,
		},
	};
	std::memcpy(
		sceneTransitionResources_.GetMappedData(frameIndex),
		&parameters,
		sizeof(parameters));

	ID3D12GraphicsCommandList6* commandList = context_.directX.GetCommandList6();
	commandList->SetPipelineState(pipeline->GetPipelineState());
	commandList->SetGraphicsRootSignature(pipeline->GetRootSignature());
	commandList->SetGraphicsRootConstantBufferView(
		pipeline->GetRootIndex(kSceneTransitionParameterName),
		sceneTransitionResources_.GetGPUVirtualAddress(frameIndex));
	commandList->DispatchMesh(1u, 1u, 1u);
}

void Renderer2D::ApplyMaterial(InstanceData2D& instance, const Material2D& material) {
	if (material.baseColorTexture.isCubeMap_) {
		throw std::invalid_argument("Material2D baseColorTexture must be a Texture2D.");
	}

	context_.directX.KeepAliveForCurrentFrame(material.baseColorTexture.renderTarget_);
	instance.baseColor = material.color;
	instance.textureIndex = material.baseColorTexture.srvIndex_;
	instance.uvScale = material.uvScale;
	instance.uvOffset = material.uvOffset;
}
