#pragma once

#include <memory>
#include <string_view>
#include <vector>

#include "Graphics/System/IGraphicsSubsystem.h"
#include "Graphics/DirectX/FrameContext/FrameContext.h"

#include "LGF/Math/MathTypes.h"
#include "LGF/Graphics/SceneTransition.h"
#include "LGF/Graphics/Rect2D.h"

#include "Graphics/Graphics2DContext.h"

namespace LGF {

	class IDrawer;
	class TriangleDrawer2D;
	class RectDrawer2D;
	class CircleDrawer2D;
	class RoundRectDrawer2D;
	class Triangle2D;
	class Rect2D;
	class Circle2D;
	class Line2D;
	class RoundRect2D;
	class Font2D;
	struct Font2DDrawOptions;
	struct Material2D;
	struct InstanceData2D;

	/// <summary>
	/// 全2D描画をするクラス
	/// </summary>
	class Renderer2D : public IGraphicsSubsystem {
	public:
		explicit Renderer2D(Graphics2DContext context);
		~Renderer2D();

		bool Initialize() override;
		void BeginFrame() override;
		void EndFrame() override;
		void Finalize() override;

		bool SetDrawingViewport(const Rect2D& viewport, const Vector2& logicalSize);

		// 各Drawerに描画コマンドを積む関数群

		void AddTriangle(const Triangle2D& triangle, const Material2D& material);

		void AddRect(const Rect2D& rect, const Material2D& material, float rotation = 0.0f, const Vector2& pivot = {});

		void AddCircle(const Circle2D& circle, const Material2D& material);

		void AddLine(const Line2D& line, const Material2D& material);

		void AddRoundRect(const RoundRect2D& roundRect, const Material2D& material);

		void AddText(
			const Font2D& font,
			std::string_view text,
			const Vector2& position,
			const Font2DDrawOptions& options);

		bool AddSceneTransition(const SceneTransitionDrawDesc& desc);

	private:
		Vector2 GetDrawingSize() const;
		Vector2 ScreenToClipSpace(const Vector2& screenPosition) const;
		void ApplyMaterial(InstanceData2D& instance, const Material2D& material);
		void DrawSceneTransition();

		// 参照
		Graphics2DContext context_;
		// 全更新用リスト
		std::vector<IDrawer*> drawerList_;

		// 描画クラス
		std::unique_ptr<TriangleDrawer2D> triangleDrawer_;
		std::unique_ptr<RectDrawer2D> rectDrawer_;
		std::unique_ptr<CircleDrawer2D> circleDrawer_;
		std::unique_ptr<RoundRectDrawer2D> roundRectDrawer_;

		SceneTransitionDrawDesc sceneTransition_;
		FrameBufferedUploadBuffer sceneTransitionResources_;
		bool hasSceneTransition_ = false;
		Rect2D viewport_{};
		Vector2 logicalSize_{};
		bool hasViewport_ = false;
	};

}
