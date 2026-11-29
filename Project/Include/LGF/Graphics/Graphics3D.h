#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string_view>

#include "LGF/Math/Matrix4x4.h"
#include "LGF/Graphics/Color.h"
#include "LGF/Graphics/Material.h"
#include "LGF/Graphics/GpuParticle3D.h"
#include "LGF/Graphics/PostProcess.h"

namespace LGF {

	class Camera3D;
	struct Billboard3D;
	class DirectionalLight;
	class PointLight;
	class ToonLighting;
	class Skybox;
	class RenderTargetTexture;

	class Box3D;
	class Capsule3D;
	class Cone3D;
	class Cylinder3D;
	class Ground3D;
	class Line3D;
	class Model;
	class ModelAnimator;
	struct ModelDrawOptions;
	class Plane3D;
	class UIPanel3D;
	class Sphere3D;
	class SphericalCap3D;
	class SphericalShellCap3D;
	class Triangle3D;

	/// <summary>カメラからの距離に応じて適用するLinear Fog設定</summary>
	struct LinearFogSettings {
		bool enabled = false;
		Vector3 color = { 0.5f, 0.5f, 0.5f }; // 線形RGB
		float startDistance = 0.0f;
		float endDistance = 100.0f;
	};

	/// <summary>カスタムRenderPassの描画設定</summary>
	struct RenderPassSettings {
		const Camera3D* camera = nullptr; // 未指定時は記録時点のメインカメラを使用
		std::optional<LinearFogSettings> fog; // 未指定時はフレーム共通のフォグを使用
	};

	namespace Graphics3D {
		/// <summary>以降の3D描画を指定したレンダーターゲットへ記録する</summary>
		void BeginRenderPass(RenderTargetTexture& renderTarget);
		/// <summary>指定カメラを使用して3D描画をレンダーターゲットへ記録する</summary>
		void BeginRenderPass(RenderTargetTexture& renderTarget, const Camera3D& camera);
		/// <summary>指定したカメラとフォグ設定で3D描画を記録する</summary>
		void BeginRenderPass(RenderTargetTexture& renderTarget, const RenderPassSettings& settings);
		/// <summary>カスタムRenderPassを終了し、通常の画面描画へ戻す</summary>
		void EndRenderPass();

		void DrawBillboard(const Billboard3D& billboard, const Vector4& color, const Texture& texture);

		GpuParticleWorldHandle CreateGpuParticleWorld(const GpuParticleWorldDesc& desc);
		bool RemoveGpuParticleWorld(GpuParticleWorldHandle handle);
		bool ClearGpuParticleWorld(GpuParticleWorldHandle handle);
		bool UpdateGpuParticleWorld(GpuParticleWorldHandle handle, float deltaTime, std::span<const GpuParticleSpawnBatch3D> spawnBatches);
		bool DrawGpuParticleWorld(GpuParticleWorldHandle handle);
		GpuParticleStatistics3D GetGpuParticleStatistics(GpuParticleWorldHandle handle);

		uint32_t GetWindowWidth();
		uint32_t GetWindowHeight();

		void SetCamera(const Camera3D& camera);
		void SetCullingCamera(const Camera3D& camera);
		void SetShadowCamera(const Camera3D& camera);
		void SetDirectionalLight(const DirectionalLight& light);
		void SetPointLight(const PointLight& light);
		/// <summary>点光源を追加する。フレームの上限に達している場合はfalseを返す。</summary>
		bool TrySetPointLight(const PointLight& light);
		void SetToonLighting(const ToonLighting& lighting);
		void SetSkybox(const Skybox& skybox);
		/// <summary>このフレームの既定のLinear Fogを設定する。距離はワールド単位。</summary>
		void SetLinearFog(const LinearFogSettings& fog);
		/// <summary>トーンマッピング前の露出をEV単位で設定する。+1で2倍、-1で半分。</summary>
		void SetExposure(float exposureEV);

		/// <summary>JsonからPost Process Profileの実行時インスタンスを作成する</summary>
		PostProcessProfileHandle CreatePostProcessProfile(const std::filesystem::path& filePath);
		bool RemovePostProcessProfile(PostProcessProfileHandle handle);
		bool IsValid(PostProcessProfileHandle handle);
		bool SetPostProcessProfile(PostProcessProfileHandle handle);
		void ResetPostProcessProfile();
		bool SetPostProcessEffectEnabled(PostProcessProfileHandle handle, std::string_view effectId, bool enabled);
		bool SetPostProcessParameter(PostProcessProfileHandle handle, std::string_view effectId, std::string_view parameterName, float value);
		bool SetPostProcessParameter(PostProcessProfileHandle handle, std::string_view effectId, std::string_view parameterName, const Vector2& value);
		bool SetPostProcessParameter(PostProcessProfileHandle handle, std::string_view effectId, std::string_view parameterName, const Vector3& value);
		bool SetPostProcessParameter(PostProcessProfileHandle handle, std::string_view effectId, std::string_view parameterName, const Vector4& value);
		/// <summary>Profileが使用する必須Tone Mappingのパラメータを上書きする</summary>
		bool SetToneMappingParameter(PostProcessProfileHandle handle, std::string_view parameterName, float value);
		bool SetToneMappingParameter(PostProcessProfileHandle handle, std::string_view parameterName, const Vector2& value);
		bool SetToneMappingParameter(PostProcessProfileHandle handle, std::string_view parameterName, const Vector3& value);
		bool SetToneMappingParameter(PostProcessProfileHandle handle, std::string_view parameterName, const Vector4& value);
		bool ClearPostProcessParameterOverride(PostProcessProfileHandle handle, std::string_view effectId, std::string_view parameterName);
		bool ClearToneMappingParameterOverride(PostProcessProfileHandle handle, std::string_view parameterName);
		bool ClearPostProcessOverrides(PostProcessProfileHandle handle);

		void Draw(const Triangle3D& triangle, const Matrix4x4& worldMatrix, const Vector4& color = Color::White);
		void Draw(const Box3D& box, const Matrix4x4& worldMatrix, const Vector4& color = Color::White);
		void Draw(const Capsule3D& capsule, const Matrix4x4& worldMatrix, const Vector4& color = Color::White);
		void Draw(const Cone3D& cone, const Matrix4x4& worldMatrix, const Vector4& color = Color::White);
		void Draw(const Cylinder3D& cylinder, const Matrix4x4& worldMatrix, const Vector4& color = Color::White);
		void Draw(const Line3D& line, const Matrix4x4& worldMatrix, const Vector4& color = Color::White);
		void Draw(const Plane3D& plane, const Matrix4x4& worldMatrix, const Vector4& color = Color::White);
		void Draw(const UIPanel3D& panel, const Matrix4x4& worldMatrix, const Vector4& color = Color::White);
		void Draw(const Ground3D& ground, const Matrix4x4& worldMatrix, const Vector4& color = Color::White);
		void Draw(const Sphere3D& sphere, const Matrix4x4& worldMatrix, const Vector4& color = Color::White);
		void Draw(const SphericalCap3D& sphericalCap, const Matrix4x4& worldMatrix, const Vector4& color = Color::White);
		void Draw(const SphericalShellCap3D& sphericalShellCap, const Matrix4x4& worldMatrix, const Vector4& color = Color::White);
		void Draw(const Model& model, const Matrix4x4& worldMatrix, const Vector4& color, const ModelDrawOptions& options);
		void Draw(const Model& model, const ModelAnimator& animator, const Matrix4x4& worldMatrix, const Vector4& color, const ModelDrawOptions& options);

		void Draw(const Triangle3D& shape, const Matrix4x4& worldMatrix, const Material3D& material);
		void Draw(const Box3D& shape, const Matrix4x4& worldMatrix, const Material3D& material);
		void Draw(const Capsule3D& shape, const Matrix4x4& worldMatrix, const Material3D& material);
		void Draw(const Cone3D& shape, const Matrix4x4& worldMatrix, const Material3D& material);
		void Draw(const Cylinder3D& shape, const Matrix4x4& worldMatrix, const Material3D& material);
		void Draw(const Line3D& shape, const Matrix4x4& worldMatrix, const Material3D& material);
		void Draw(const Plane3D& shape, const Matrix4x4& worldMatrix, const Material3D& material);
		void Draw(const Ground3D& shape, const Matrix4x4& worldMatrix, const Material3D& material);
		void Draw(const Sphere3D& shape, const Matrix4x4& worldMatrix, const Material3D& material);
		void Draw(const SphericalCap3D& shape, const Matrix4x4& worldMatrix, const Material3D& material);
		void Draw(const SphericalShellCap3D& shape, const Matrix4x4& worldMatrix, const Material3D& material);

	}

}
