#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace LGF {

	class IGraphicsSubsystem;
	class DirectXCore;
	class PipelineManager;
	class Camera3DSystem;
	class DirectionalLightSystem;
	class PointLightSystem;
	class ToonLightingSystem;
	class SkyboxSystem;
	class ShadowMapSystem;
	class Renderer3D;
	class Camera2DSystem;
	class Renderer2D;
	class TextureManager;
	class FontManager;
	class ModelManager;
	class ImGuiSystem;
	class GpuPhysicsParticleBackend;
	class PostProcessSystem;
	class EffekseerSystem;

	struct GraphicsInitDesc {
		void* windowHandle = nullptr;
		uint32_t width = 0;
		uint32_t height = 0;
		std::filesystem::path assetRoot;
		// falseの場合はContext 0のみを使い、毎フレームGPUの完了を待つ。
		bool multiFrameContextEnabled = true;
		bool vsyncEnabled = true;
		// 非常に重いため通常のDebug実行では無効。GPU検証が必要な場合だけ有効化する。
		bool gpuBasedValidationEnabled = false;
	};

	/// <summary>
	/// 描画フレームワークのライフサイクルを管理するクラス。
	/// Runtime層からネイティブウィンドウ情報を受け取り、Window/Inputには依存しない。
	/// </summary>
	class GraphicsSystem {
	public:
		GraphicsSystem();
		~GraphicsSystem();

		bool Initialize(const GraphicsInitDesc& desc);
		/// <summary>Initializeが失敗した箇所と理由を取得する。</summary>
		const std::wstring& GetInitializationError() const;
		bool Finalize();
		bool Resize(uint32_t width, uint32_t height);

		void BeginFrame();
		void EndFrame();

		bool HandleWindowMessage(
			void* windowHandle,
			uint32_t message,
			uintptr_t wParam,
			intptr_t lParam);

	private:
		std::vector<IGraphicsSubsystem*> subsystems_;
		std::unique_ptr<DirectXCore> directX_;
		std::unique_ptr<PipelineManager> pipelineManager_;
		std::unique_ptr<TextureManager> textureManager_;
		std::unique_ptr<FontManager> fontManager_;
		std::unique_ptr<ModelManager> modelManager_;
		std::unique_ptr<Camera3DSystem> camera3DSystem_;
		std::unique_ptr<DirectionalLightSystem> directionalLightSystem_;
		std::unique_ptr<PointLightSystem> pointLightSystem_;
		std::unique_ptr<ToonLightingSystem> toonLightingSystem_;
		std::unique_ptr<SkyboxSystem> skyboxSystem_;
		std::unique_ptr<ShadowMapSystem> shadowMapSystem_;
		std::unique_ptr<GpuPhysicsParticleBackend> gpuPhysicsParticleBackend_;
		std::unique_ptr<Renderer3D> renderer3D_;
		std::unique_ptr<Camera2DSystem> camera2DSystem_;
		std::unique_ptr<Renderer2D> renderer2D_;
		std::unique_ptr<ImGuiSystem> imguiSystem_;
		std::unique_ptr<PostProcessSystem> postProcessSystem_;
		std::unique_ptr<EffekseerSystem> effekseerSystem_;
		bool isFrameRenderable_ = false;
		bool isLoggerInitialized_ = false;
		std::wstring initializationError_;
	};

}
