#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <string>

#include <d3d12.h>

#include "Graphics/DirectX/FrameContext/FrameContext.h"

#include "Graphics/DirectX/ComPtr/ComPtr.h"
#include "LGF/Math/Vector3.h"

namespace LGF {

	class Device;
	class Command;
	class DescriptorHeapFactory;
	class RTVManager;
	class DSVManager;
	class SRVUAVManager;
	class ResourceFactory;
	class Viewport;
	class ScissorRect;
	class SwapChain;
	class DepthStencil;
	class Fence;
	class ShaderCompiler;
	class PipelineManager;
	class RenderTexture;
	class RenderTextureManager;
	class DirectionalLightSystem;
	class PointLightSystem;
	class ToonLightingSystem;
	class Camera3DSystem;
	class SkyboxSystem;
	class ShadowMapSystem;
	struct RenderPassTargetResource;
	struct LinearFogSettings;

	/// <summary>
	/// DirectXコアシステム
	/// </summary>
	class DirectXCore {
	public:
		struct ResMgr {
			RTVManager* rtv;
			DSVManager* dsv;
			SRVUAVManager* srvuav;
		};
	public:
		DirectXCore(
			void* windowHandle,
			uint32_t width,
			uint32_t height,
			bool multiFrameContextEnabled = true,
			bool vsyncEnabled = true,
			bool gpuBasedValidationEnabled = false);
		~DirectXCore();

		bool Initialize(std::wstring& message);
		bool BeginFrame();
		void SetRenderTargets(std::span<RenderTexture* const> renderTextures, bool useDepthStencil = true);
		void ClearRenderTargets(std::span<RenderTexture* const> renderTextures);
		void RestoreGBufferRenderTargets();
		void BeginRenderPass(const RenderPassTargetResource& target);
		void DrawLightingToRenderTarget(
			const RenderPassTargetResource& target,
			PipelineManager& pipelineManager,
			DirectionalLightSystem& lightSystem,
			PointLightSystem& pointLightSystem,
			ToonLightingSystem& toonLightingSystem,
			Camera3DSystem& cameraSystem,
			SkyboxSystem& skyboxSystem,
			ShadowMapSystem& shadowMapSystem);
		void DrawLightingToSceneColor(
			PipelineManager& pipelineManager,
			DirectionalLightSystem& lightSystem,
			PointLightSystem& pointLightSystem,
			ToonLightingSystem& toonLightingSystem,
			Camera3DSystem& cameraSystem,
			SkyboxSystem& skyboxSystem,
			ShadowMapSystem& shadowMapSystem);
		void DrawSceneToSwapChain(PipelineManager& pipelineManager);
		void BeginTransparentPass();
		void DrawDepthToSwapChain(PipelineManager& pipelineManager);
		void SetExposure(float exposureEV);
		void SetLinearFog(const LinearFogSettings& fog);
		void UploadLinearFog(uint32_t renderPassIndex, const LinearFogSettings* fog = nullptr);
		void EndFrame();
		void Finalize();
		void WaitIdle();
		void WaitIdleAndReleaseFrameResources();
		void KeepAliveForCurrentFrame(std::shared_ptr<const void> resource);
		bool Resize(uint32_t width, uint32_t height);
		uint32_t GetRenderWidth() const;
		uint32_t GetRenderHeight() const;
		uint32_t GetCurrentFrameContextIndex() const;
		uint32_t GetFrameContextCountInUse() const;

		ID3D12Device* GetDevice();
		ID3D12GraphicsCommandList* GetCommandList();
		ID3D12GraphicsCommandList6* GetCommandList6();
		ID3D12CommandQueue* GetCommandQueue();

		ResourceFactory* GetResourceFactory();
		ShaderCompiler* GetShaderCompiler();
		RenderTextureManager* GetRenderTextureManager();
		RenderTexture* GetSceneColor();
		RenderTexture* GetGBufferAlbedo();
		RenderTexture* GetGBufferNormal();
		RenderTexture* GetGBufferMaterial();
		DepthStencil* GetDepthStencil();
		D3D12_CPU_DESCRIPTOR_HANDLE GetCurrentBackBufferRTVHandle();
		void SetViewportAndScissor(uint32_t width, uint32_t height);

		ResMgr GetResMgr();

	private:
		struct ToneMappingForGPU {
			float exposureEV = 0.0f;
			float padding[3]{};
		};
		static_assert(sizeof(ToneMappingForGPU) == 16u);

		struct LinearFogForGPU {
			Vector3 color{};
			uint32_t enabled = 0u;
			float startDistance = 0.0f;
			float endDistance = 0.0f;
			float padding[2]{};
		};
		static_assert(sizeof(LinearFogForGPU) == 32u);

		static LinearFogForGPU MakeLinearFogData(const LinearFogSettings& fog);
		D3D12_GPU_VIRTUAL_ADDRESS GetLinearFogAddress(uint32_t renderPassIndex) const;

	private:
		uint32_t renderWidth_ = 0u;
		uint32_t renderHeight_ = 0u;

		std::unique_ptr<Device> device_;
		std::unique_ptr<Command> command_;
		std::unique_ptr<DescriptorHeapFactory> descriptorHeapFactory_;
		std::unique_ptr<RTVManager> rtvManager_;
		std::unique_ptr<DSVManager> dsvManager_;
		std::unique_ptr<SRVUAVManager> srvUavManager_;
		std::unique_ptr<ResourceFactory> resourceFactory_;
		std::unique_ptr<Viewport> viewport_;
		std::unique_ptr<ScissorRect> scissorRect_;
		std::unique_ptr<SwapChain> swapChain_;
		std::unique_ptr<DepthStencil> depthStencil_;
		std::unique_ptr<Fence> fence_;
		std::unique_ptr<ShaderCompiler> shaderCompiler_;
		std::unique_ptr<RenderTextureManager> renderTextureManager_;
		RenderTexture* sceneColor_ = nullptr;
		RenderTexture* gBufferAlbedo_ = nullptr;
		RenderTexture* gBufferNormal_ = nullptr;
		RenderTexture* gBufferMaterial_ = nullptr;
		FrameBufferedUploadBuffer toneMappingResources_;
		ToneMappingForGPU toneMappingData_{};
		FrameBufferedUploadBuffer linearFogResources_;
		LinearFogForGPU linearFogData_{};
		uint32_t currentFrameContextIndex_ = 0u;
		bool multiFrameContextEnabled_ = true;
		bool vsyncEnabled_ = true;
		bool gpuBasedValidationEnabled_{};

		void* windowHandle_ = nullptr;
	};

}
