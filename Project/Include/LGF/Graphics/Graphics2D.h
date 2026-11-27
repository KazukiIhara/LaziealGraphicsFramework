#pragma once

#include <cstdint>

#include "LGF/Graphics/Color.h"

namespace LGF {

	class Camera2D;
	struct Vector2;
	struct Material2D;
	struct SceneTransitionDrawDesc;

	class Triangle2D;
	class Rect2D;
	class Circle2D;
	class Line2D;
	class RoundRect2D;
	class Sprite;

	namespace Graphics2D {

		/// <summary>
		/// 現在のウィンドウの横幅を取得
		/// </summary>
		uint32_t GetWindowWidth();

		/// <summary>
		/// 現在のウィンドウの縦幅を取得
		/// </summary>
		uint32_t GetWindowHeight();

		/// <summary>
		/// 使用するカメラをセットする
		/// </summary>
		void SetCamera(const Camera2D& camera);

		/// <summary>そのフレームの2D描画を指定領域に収める。描画を登録する前に呼ぶ。</summary>
		bool SetDrawingViewport(const Rect2D& viewport, const Vector2& logicalSize);

		/// <summary>
		/// 三角形描画
		/// </summary>
		void Draw(
			const Triangle2D& triangle,
			const Vector4& color = Color::White);
		void Draw(const Triangle2D& triangle, const Material2D& material);

		/// <summary>
		/// 四角形描画
		/// </summary>
		void Draw(
			const Rect2D& rect,
			const Vector4& color = Color::White);
		void Draw(const Rect2D& rect, const Material2D& material);

		/// <summary>
		/// 円描画
		/// </summary>
		void Draw(
			const Circle2D& circle,
			const Vector4& color = Color::White);
		void Draw(const Circle2D& circle, const Material2D& material);

		/// <summary>
		/// 線分描画
		/// </summary>
		void Draw(
			const Line2D& line,
			const Vector4& color = Color::White);
		void Draw(const Line2D& line, const Material2D& material);

		/// <summary>
		/// 角丸四角形描画
		/// </summary>
		void Draw(
			const RoundRect2D& roundRect,
			const Vector4& color = Color::White);
		void Draw(const RoundRect2D& roundRect, const Material2D& material);

		/// <summary>
		/// スプライト描画
		/// </summary>
		void Draw(
			const Sprite& sprite,
			const Vector4& color = Color::White);

		/// <summary>
		/// シーン描画の最前面に遷移用フルスクリーンエフェクトを描画する。
		/// </summary>
		bool DrawSceneTransition(const SceneTransitionDrawDesc& desc);

	}
}
