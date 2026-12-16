#include "LGF/Graphics/Texture.h"

#include <cassert>
#include <stdexcept>

#include "TextureSystemInternal.h"
#include "TextureManager.h"

namespace {
	LGF::TextureManager* g_textureManager = nullptr;
}

void LGF::TextureSystem::Internal::SetTextureManager(TextureManager* textureManager) {
	assert(textureManager != nullptr);
	g_textureManager = textureManager;
}

void LGF::TextureSystem::Internal::ResetTextureManager() {
	g_textureManager = nullptr;
}

LGF::Texture::Texture(const std::filesystem::path& filePath, const TextureLoadDesc& desc) {
	if (!g_textureManager) {
		throw std::runtime_error("Texture must be loaded after framework initialization.");
	}

	const auto& data = g_textureManager->Load(filePath, desc);
	srvIndex_ = data.srvIndex;
	isCubeMap_ = data.metaData.IsCubemap();
	resource_ = data.resource.Get();
	filePath_ = filePath;
}

LGF::Texture::~Texture() = default;

LGF::Texture LGF::Texture::White() {
	if (!g_textureManager) {
		throw std::runtime_error("Texture must be loaded after framework initialization.");
	}

	// 他の画像と同じキャッシュを使い、GPUリソースの寿命を揃える。
	const uint8_t pixel[] = { 255, 255, 255, 255 };
	const auto& data = g_textureManager->LoadFromPixels(
		L"LGF.White", pixel, 1u, 1u, sizeof(pixel), TextureLoadDesc::Color());
	Texture texture;
	texture.srvIndex_ = data.srvIndex;
	texture.resource_ = data.resource.Get();
	return texture;
}

bool LGF::Texture::TryLoad(const std::filesystem::path& filePath, std::string& error, const TextureLoadDesc& desc) {
	try {
		*this = Texture(filePath, desc);
		error.clear();
		return true;
	} catch (const std::exception& exception) {
		error = exception.what();
		return false;
	}
}

const std::filesystem::path& LGF::Texture::GetFilePath() const {
	return filePath_;
}

uint32_t LGF::Texture::GetWidth() const {
	return resource_ ? static_cast<uint32_t>(resource_->GetDesc().Width) : 0u;
}

uint32_t LGF::Texture::GetHeight() const {
	return resource_ ? resource_->GetDesc().Height : 0u;
}

LGF::TextureLoadDesc LGF::TextureLoadDesc::Color() {
	return {
		.dimension = TextureDimension::Texture2D,
		.colorSpace = TextureColorSpace::SRGB,
		.generateMipMaps = true,
	};
}

LGF::TextureLoadDesc LGF::TextureLoadDesc::Data() {
	return {
		.dimension = TextureDimension::Texture2D,
		.colorSpace = TextureColorSpace::Linear,
		.generateMipMaps = true,
	};
}

LGF::TextureLoadDesc LGF::TextureLoadDesc::NormalMap() {
	return Data();
}

LGF::TextureLoadDesc LGF::TextureLoadDesc::Cubemap() {
	return {
		.dimension = TextureDimension::TextureCube,
		.colorSpace = TextureColorSpace::SRGB,
		.generateMipMaps = true,
	};
}
