#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "LGF/Math/MathUtils.h"
#include "LGF/Math/Vector4.h"
#include "Color.h"
#include "Material.h"

namespace LGF {
	struct ModelDebugDraw {
		bool showMeshletColors = false;
		bool showMeshletBoundingSpheres = false;
		Vector4 meshletBoundingSphereColor = Color::Lime;
	};

	/// <summary>
	/// モデル描画ごとの設定。今後の描画機能はこの構造体へ追加する。
	/// </summary>
	struct ModelDrawOptions {
		Vector4 color = Color::White;
		bool enableNormalMap = true;
		float normalScale = 1.0f;
		float metallicScale = 1.0f;
		float roughnessScale = 1.0f;
		float occlusionStrength = 1.0f;
		bool unlit = false;
		ShadingModel3D shadingModel = ShadingModel3D::SceneDefault;
		ToonMaterial3D toonLighting{};
		ModelDebugDraw debugDraw{};
	};

	struct ModelInstance3D {
		Matrix4x4 worldMatrix;
		Vector4 color = Color::White;
	};

	struct ModelBounds {
		Vector3 min{};
		Vector3 max{};
	};

	struct ModelResource;
	struct ModelAnimatorResource;
	class Renderer3D;
	class ModelAnimator;

	/// <summary>
	/// ファイルから読み込んだ3Dモデル
	/// </summary>
	class Model {
	public:
		Model() = default;
		explicit Model(const std::filesystem::path& filePath, bool keepGeometry = false);
		~Model();

		/// <summary>読み込み失敗時は元の内容を維持し、errorに理由を返す。</summary>
		bool TryLoad(const std::filesystem::path& filePath, std::string& error, bool keepGeometry = false);

		/// <summary>モデル全体のローカル座標での境界。</summary>
		const ModelBounds& GetBounds() const;
		/// <summary>keepGeometryを指定したモデルの静止メッシュと交差する最短距離を返す。座標と距離はモデル空間。</summary>
		std::optional<float> IntersectRay(const Vector3& origin, const Vector3& direction, float maxDistance) const;

		void Draw(
			const Matrix4x4& worldMatrix = Math::Identity4x4(),
			const ModelDrawOptions& options = {}
		) const;
		void Draw(
			const Matrix4x4& worldMatrix,
			const ModelAnimator& animator,
			const ModelDrawOptions& options = {}
		) const;

		void DrawInstanced(
			std::span<const ModelInstance3D> instances,
			const ModelDrawOptions& options = {}
		) const;
		void DrawInstanced(
			std::span<const ModelInstance3D> instances,
			const ModelAnimator& animator,
			const ModelDrawOptions& options = {}
		) const;

		const std::filesystem::path& GetFilePath() const;
		bool IsValid() const;

	private:
		friend class Renderer3D;
		friend class ModelAnimator;
		friend class GpuPhysicsParticleBackend;

		std::shared_ptr<ModelResource> resource_;
		std::filesystem::path filePath_;
	};

	struct ModelAnimationPlayOptions {
		bool loop = true;
		float playbackSpeed = 1.0f;
		float fadeDuration = 0.0f;
	};

	/// <summary>
	/// Modelごとのアニメーション再生状態。同じModelAnimatorを使った描画は同じ姿勢としてまとめられる。
	/// </summary>
	class ModelAnimator {
	public:
		ModelAnimator() = default;
		explicit ModelAnimator(const Model& model);
		~ModelAnimator();

		bool Play(std::string_view animationName, const ModelAnimationPlayOptions& options = {});
		void Stop();
		void Update(float deltaTime);

		std::vector<std::string> GetAnimationNames() const;
		std::string_view GetCurrentAnimationName() const;
		bool IsPlaying() const;
		bool IsValid() const;

	private:
		friend class Model;
		friend class Renderer3D;

		std::shared_ptr<ModelAnimatorResource> resource_;
	};

}
