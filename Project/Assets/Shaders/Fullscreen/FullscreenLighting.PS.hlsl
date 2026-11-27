Texture2D<float4> gGBufferAlbedo : register(t0);
Texture2D<float4> gGBufferNormal : register(t1);
Texture2D<float4> gGBufferMaterial : register(t2);
Texture2D<float> gDepthTexture : register(t3);
Texture2D<float> gShadowMap[4] : register(t4);

struct CameraData3D
{
	float4x4 viewProj;
	float4x4 inverseViewProj;
	float3 worldPos;
	float padding;
	float4 frustumPlanes[6];
};

ConstantBuffer<CameraData3D> gCamera : register(b1);

cbuffer gShadowCamera : register(b3)
{
	float4x4 gShadowViewProjections[4];
	float4x4 gShadowView;
	float4 gCascadeSplitDepths;
	float4 gShadowSettings;
};

cbuffer SkyboxData : register(b2)
{
	uint gSkyboxTextureIndex;
	uint gIrradianceTextureIndex;
	uint gPrefilteredTextureIndex;
	uint gBrdfLutTextureIndex;
	float gSkyboxIntensity;
	float gSkyboxRotation;
	uint gPrefilteredMipCount;
	float gSkyboxPadding;
};

SamplerState gSkyboxSampler : register(s0);

cbuffer DirectionalLightData : register(b0)
{
	float3 gDirectionalLightDirection;
	float gDirectionalLightIntensity;
	float3 gDirectionalLightColor;
	float gDirectionalLightPadding;
};

struct PointLightData
{
	float3 position;
	float intensity;
	float3 color;
	float range;
};

StructuredBuffer<PointLightData> gPointLights : register(t8);

cbuffer PointLightCountData : register(b4)
{
	uint gPointLightCount;
	float3 gPointLightCountPadding;
};

cbuffer ToonLightingData : register(b5)
{
	float3 gToonShadowColor;
	uint gToonLightingEnabled;
	float3 gToonMiddleColor;
	float gToonShadowThreshold;
	float3 gToonLightColor;
	float gToonLightThreshold;
	float gToonSmoothness;
	float3 gToonLightingPadding;
};

cbuffer LinearFogData : register(b6)
{
	float3 gLinearFogColor;
	uint gLinearFogEnabled;
	float gLinearFogStartDistance;
	float gLinearFogEndDistance;
	float2 gLinearFogPadding;
};

struct ToonMaterialData
{
	float3 shadowColor;
	float shadowThreshold;
	float3 middleColor;
	float lightThreshold;
	float3 lightColor;
	float smoothness;
	float4 padding;
};

StructuredBuffer<ToonMaterialData> gToonMaterials : register(t9);

struct FullscreenVertex
{
	float4 position : SV_Position;
};

static const float kPi = 3.14159265359f;
static const float kTwoPi = kPi * 2.0f;

float3 FresnelSchlick(float cosTheta, float3 reflectanceAtNormal)
{
	return reflectanceAtNormal +
		(1.0f - reflectanceAtNormal) * pow(1.0f - cosTheta, 5.0f);
}

float DistributionGGX(float3 normal, float3 halfway, float roughness)
{
	const float alpha = roughness * roughness;
	const float alphaSquared = alpha * alpha;
	const float normalDotHalfway = saturate(dot(normal, halfway));
	const float denominator =
		normalDotHalfway * normalDotHalfway * (alphaSquared - 1.0f) + 1.0f;
	return alphaSquared / max(kPi * denominator * denominator, 1.0e-6f);
}

float GeometrySchlickGGX(float normalDotDirection, float roughness)
{
	const float remappedRoughness = roughness + 1.0f;
	const float k = remappedRoughness * remappedRoughness / 8.0f;
	return normalDotDirection /
		max(normalDotDirection * (1.0f - k) + k, 1.0e-6f);
}

float GeometrySmith(float3 normal, float3 view, float3 light, float roughness)
{
	return GeometrySchlickGGX(saturate(dot(normal, view)), roughness) *
		GeometrySchlickGGX(saturate(dot(normal, light)), roughness);
}

float3 CalculateDirectLighting(
	float3 albedo,
	float3 normal,
	float3 viewDirection,
	float3 lightDirection,
	float3 radiance,
	float roughness,
	float metallic)
{
	const float3 halfwayDirection = normalize(viewDirection + lightDirection);
	const float normalDotLight = saturate(dot(normal, lightDirection));
	const float normalDotView = saturate(dot(normal, viewDirection));
	const float3 reflectanceAtNormal = lerp(float3(0.04f, 0.04f, 0.04f), albedo, metallic);
	const float3 fresnel = FresnelSchlick(
		saturate(dot(halfwayDirection, viewDirection)),
		reflectanceAtNormal);
	const float distribution = DistributionGGX(normal, halfwayDirection, roughness);
	const float geometry = GeometrySmith(normal, viewDirection, lightDirection, roughness);
	const float3 specular =
		distribution * geometry * fresnel /
		max(4.0f * normalDotView * normalDotLight, 1.0e-6f);
	const float3 diffuseWeight = (1.0f - fresnel) * (1.0f - metallic);
	const float3 diffuse = diffuseWeight * albedo / kPi;
	return (diffuse + specular) * radiance * normalDotLight;
}

float CalculateToonWeight(
	float normalDotLight,
	float threshold,
	ToonMaterialData material)
{
	if (material.smoothness <= 1.0e-5f)
	{
		return normalDotLight >= threshold ? 1.0f : 0.0f;
	}
	return smoothstep(
		threshold - material.smoothness,
		threshold + material.smoothness,
		normalDotLight);
}

float3 CalculateToonColor(float normalDotLight, ToonMaterialData material)
{
	const float shadowWeight = CalculateToonWeight(
		normalDotLight,
		material.shadowThreshold,
		material);
	const float lightWeight = CalculateToonWeight(
		normalDotLight,
		material.lightThreshold,
		material);
	const float3 middleColor = lerp(
		material.shadowColor,
		material.middleColor,
		shadowWeight);
	return lerp(middleColor, material.lightColor, lightWeight);
}

float3 CalculateToonDirectLighting(
	float3 albedo,
	float3 normal,
	float3 lightDirection,
	float3 radiance,
	ToonMaterialData material)
{
	const float normalDotLight = saturate(dot(normal, lightDirection));
	const float3 toonColor = CalculateToonColor(normalDotLight, material);
	const float3 directColor = max(toonColor - material.shadowColor, 0.0f);
	return albedo * directColor * radiance;
}

float3 ReconstructWorldPosition(int2 pixel, float depth)
{
	uint width;
	uint height;
	gDepthTexture.GetDimensions(width, height);
	const float2 uv = (float2(pixel) + 0.5f) / float2(width, height);
	const float4 clipPosition = float4(
		uv.x * 2.0f - 1.0f,
		1.0f - uv.y * 2.0f,
		depth,
		1.0f);
	const float4 worldPosition = mul(clipPosition, gCamera.inverseViewProj);
	return worldPosition.xyz / max(worldPosition.w, 1.0e-6f);
}

float3 ApplyLinearFog(float3 color, float3 worldPosition)
{
	const float cameraDistance = distance(gCamera.worldPos, worldPosition);
	const float fogAmount = saturate(
		(cameraDistance - gLinearFogStartDistance) / (gLinearFogEndDistance - gLinearFogStartDistance));
	return lerp(color, gLinearFogColor, fogAmount);
}

float SampleCascadeShadow(
	uint cascadeIndex,
	float3 worldPosition,
	float3 normal,
	float3 lightDirection)
{
	const float4 lightClip = mul(
		float4(worldPosition, 1.0f),
		gShadowViewProjections[cascadeIndex]);
	if (lightClip.w <= 0.0f)
	{
		return 1.0f;
	}

	const float3 lightNdc = lightClip.xyz / lightClip.w;
	const float2 shadowUv = float2(lightNdc.x * 0.5f + 0.5f, 0.5f - lightNdc.y * 0.5f);
	if (any(shadowUv < 0.0f) || any(shadowUv > 1.0f) || lightNdc.z < 0.0f || lightNdc.z > 1.0f)
	{
		return 1.0f;
	}

	uint shadowWidth;
	uint shadowHeight;
	const uint shadowMapIndex = NonUniformResourceIndex(cascadeIndex);
	gShadowMap[shadowMapIndex].GetDimensions(shadowWidth, shadowHeight);
	const int2 maximumPixel = int2(shadowWidth - 1u, shadowHeight - 1u);
	const int2 shadowPixel = clamp(
		int2(shadowUv * float2(shadowWidth, shadowHeight)),
		int2(0, 0),
		maximumPixel);
	const float bias = max(
		gShadowSettings.x * (1.0f - saturate(dot(normal, lightDirection))),
		gShadowSettings.x * 0.25f);

	float visibility = 0.0f;
	[unroll]
	for (int y = -1; y <= 1; ++y)
	{
		[unroll]
		for (int x = -1; x <= 1; ++x)
		{
			const int2 samplePixel = clamp(
				shadowPixel + int2(x, y),
				int2(0, 0),
				maximumPixel);
			const float storedDepth = gShadowMap[shadowMapIndex].Load(
				int3(samplePixel, 0));
			visibility += lightNdc.z - bias <= storedDepth ? 1.0f : 0.0f;
		}
	}
	return visibility / 9.0f;
}

float CalculateShadow(float3 worldPosition, float3 normal, float3 lightDirection)
{
	const float viewDepth = mul(float4(worldPosition, 1.0f), gShadowView).z;
	if (viewDepth < gShadowSettings.z || viewDepth > gCascadeSplitDepths.w)
	{
		return 1.0f;
	}

	uint cascadeIndex = 0u;
	cascadeIndex += viewDepth > gCascadeSplitDepths.x;
	cascadeIndex += viewDepth > gCascadeSplitDepths.y;
	cascadeIndex += viewDepth > gCascadeSplitDepths.z;

	const float shadow = SampleCascadeShadow(
		cascadeIndex,
		worldPosition,
		normal,
		lightDirection);
	if (cascadeIndex + 1u >= 4u)
	{
		return shadow;
	}

	const float cascadeNear = cascadeIndex == 0u
		? gShadowSettings.z
		: gCascadeSplitDepths[cascadeIndex - 1u];
	const float cascadeFar = gCascadeSplitDepths[cascadeIndex];
	const float blendWidth = (cascadeFar - cascadeNear) * gShadowSettings.y;
	const float blendAmount = saturate(
		(viewDepth - (cascadeFar - blendWidth)) / max(blendWidth, 1.0e-6f));
	if (blendAmount <= 0.0f)
	{
		return shadow;
	}

	const float nextShadow = SampleCascadeShadow(
		cascadeIndex + 1u,
		worldPosition,
		normal,
		lightDirection);
	return lerp(shadow, nextShadow, blendAmount);
}

float3 FresnelSchlickRoughness(float cosTheta, float3 reflectanceAtNormal, float roughness)
{
	return reflectanceAtNormal +
		(max(1.0f - roughness, reflectanceAtNormal) - reflectanceAtNormal) *
		pow(1.0f - cosTheta, 5.0f);
}

float3 RotateEnvironmentDirection(float3 direction)
{
	const float cosine = cos(gSkyboxRotation);
	const float sine = sin(gSkyboxRotation);
	return float3(
		direction.x * cosine + direction.z * sine,
		direction.y,
		-direction.x * sine + direction.z * cosine);
}

float3 SampleSkybox(int2 pixel)
{
	if (gSkyboxTextureIndex == 0xffffffffu)
	{
		return 0.0f;
	}

	const float3 farPosition = ReconstructWorldPosition(pixel, 1.0f);
	const float3 direction = normalize(farPosition - gCamera.worldPos);
	float2 uv;
	uv.x = frac(atan2(direction.x, direction.z) / kTwoPi + 0.5f + gSkyboxRotation / kTwoPi);
	uv.y = acos(clamp(direction.y, -1.0f, 1.0f)) / kPi;

	Texture2D<float4> skyboxTexture = ResourceDescriptorHeap[gSkyboxTextureIndex];
	uint textureWidth;
	uint textureHeight;
	skyboxTexture.GetDimensions(textureWidth, textureHeight);
	const float halfTexelY = 0.5f / max(float(textureHeight), 1.0f);
	uv.y = clamp(uv.y, halfTexelY, 1.0f - halfTexelY);
	return max(skyboxTexture.SampleLevel(gSkyboxSampler, uv, 0.0f).rgb, 0.0f) * gSkyboxIntensity;
}

float4 main(FullscreenVertex input) : SV_Target0
{
	int2 pixel = int2(input.position.xy);

	// GBufferの取得
	float4 albedo = gGBufferAlbedo.Load(int3(pixel, 0));
	float4 normalData = gGBufferNormal.Load(int3(pixel, 0));
	float3 normal = normalize(normalData.xyz);
	float4 material = gGBufferMaterial.Load(int3(pixel, 0));
	float depth = gDepthTexture.Load(int3(pixel, 0));

	// 背景ピクセルの出力
	if (depth >= 1.0f)
	{
		return gSkyboxTextureIndex == 0xffffffffu
			? albedo
			: float4(SampleSkybox(pixel), 1.0f);
	}

	// Unlitマテリアルはライティングを省略し、フォグのみ適用する
	if (normalData.w > 0.5f)
	{
		if (gLinearFogEnabled != 0u)
		{
			albedo.rgb = ApplyLinearFog(albedo.rgb, ReconstructWorldPosition(pixel, depth));
		}
		return albedo;
	}

	const float ambientOcclusion = saturate(material.r);
	const float roughness = clamp(material.g, 0.045f, 1.0f);
	const float metallic = saturate(material.b);
	const uint lightingMaterialId = uint(round(material.a * 255.0f));
	const bool useToonLighting = lightingMaterialId >= 2u ||
		(lightingMaterialId == 0u && gToonLightingEnabled != 0u);
	ToonMaterialData toonMaterial;
	toonMaterial.shadowColor = gToonShadowColor;
	toonMaterial.shadowThreshold = gToonShadowThreshold;
	toonMaterial.middleColor = gToonMiddleColor;
	toonMaterial.lightThreshold = gToonLightThreshold;
	toonMaterial.lightColor = gToonLightColor;
	toonMaterial.smoothness = gToonSmoothness;
	toonMaterial.padding = 0.0f;
	if (lightingMaterialId >= 2u)
	{
		toonMaterial = gToonMaterials[lightingMaterialId];
	}
	const float3 worldPosition = ReconstructWorldPosition(pixel, depth);
	const float3 viewDirection = normalize(gCamera.worldPos - worldPosition);
	const float normalDotView = saturate(dot(normal, viewDirection));

	const float3 reflectanceAtNormal = lerp(float3(0.04f, 0.04f, 0.04f), albedo.rgb, metallic);
	const float3 directionalLightDirection = normalize(-gDirectionalLightDirection);
	const float3 directionalRadiance =
		gDirectionalLightColor * gDirectionalLightIntensity;
	const float directionalShadow = CalculateShadow(
		worldPosition,
		normal,
		directionalLightDirection);
	float3 directLighting = useToonLighting
		? CalculateToonDirectLighting(
			albedo.rgb,
			normal,
			directionalLightDirection,
			directionalRadiance,
			toonMaterial) * directionalShadow
		: CalculateDirectLighting(
			albedo.rgb,
			normal,
			viewDirection,
			directionalLightDirection,
			directionalRadiance,
			roughness,
			metallic) * directionalShadow;

	for (uint pointLightIndex = 0u;
		pointLightIndex < gPointLightCount;
		++pointLightIndex)
	{
		const PointLightData pointLight = gPointLights[pointLightIndex];
		const float3 pointLightOffset = pointLight.position - worldPosition;
		const float pointLightDistance = length(pointLightOffset);
		if (pointLightDistance >= pointLight.range || pointLightDistance <= 1.0e-6f)
		{
			continue;
		}

		const float3 pointLightDirection = pointLightOffset / pointLightDistance;
		float pointLightAttenuation = saturate(
			1.0f - pointLightDistance / max(pointLight.range, 1.0e-6f));
		pointLightAttenuation *= pointLightAttenuation;
		const float3 pointLightRadiance =
			pointLight.color * pointLight.intensity * pointLightAttenuation;
		directLighting += useToonLighting
			? CalculateToonDirectLighting(
				albedo.rgb,
				normal,
				pointLightDirection,
				pointLightRadiance,
				toonMaterial)
			: CalculateDirectLighting(
				albedo.rgb,
				normal,
				viewDirection,
				pointLightDirection,
				pointLightRadiance,
				roughness,
				metallic);
	}
	float3 ambient = useToonLighting
		? albedo.rgb * toonMaterial.shadowColor * ambientOcclusion
		: albedo.rgb * 0.03f * ambientOcclusion;
	const bool hasIbl =
		gIrradianceTextureIndex != 0xffffffffu &&
		gPrefilteredTextureIndex != 0xffffffffu &&
		gBrdfLutTextureIndex != 0xffffffffu &&
		gPrefilteredMipCount > 0u;
	if (!useToonLighting && hasIbl)
	{
		TextureCube<float4> irradianceTexture = ResourceDescriptorHeap[gIrradianceTextureIndex];
		TextureCube<float4> prefilteredTexture = ResourceDescriptorHeap[gPrefilteredTextureIndex];
		Texture2D<float2> brdfLutTexture = ResourceDescriptorHeap[gBrdfLutTextureIndex];

		const float3 environmentNormal = RotateEnvironmentDirection(normal);
		const float3 reflectionDirection = RotateEnvironmentDirection(reflect(-viewDirection, normal));
		const float3 environmentFresnel = FresnelSchlickRoughness(
			normalDotView,
			reflectanceAtNormal,
			roughness);
		const float3 environmentDiffuseWeight =
			(1.0f - environmentFresnel) * (1.0f - metallic);
		const float3 irradiance = irradianceTexture.SampleLevel(
			gSkyboxSampler,
			environmentNormal,
			0.0f).rgb;
		const float3 diffuseIbl = environmentDiffuseWeight * albedo.rgb * irradiance / kPi;

		const float prefilteredMip = roughness * float(gPrefilteredMipCount - 1u);
		const float3 prefilteredColor = prefilteredTexture.SampleLevel(
			gSkyboxSampler,
			reflectionDirection,
			prefilteredMip).rgb;
		uint brdfWidth;
		uint brdfHeight;
		brdfLutTexture.GetDimensions(brdfWidth, brdfHeight);
		const float2 brdfHalfTexel = 0.5f / max(float2(brdfWidth, brdfHeight), 1.0f);
		const float2 brdfUv = clamp(
			float2(normalDotView, roughness),
			brdfHalfTexel,
			1.0f - brdfHalfTexel);
		const float2 brdf = brdfLutTexture.SampleLevel(gSkyboxSampler, brdfUv, 0.0f);
		const float3 specularIbl = prefilteredColor *
			(environmentFresnel * brdf.x + brdf.y);

		ambient = (diffuseIbl + specularIbl) *
			gSkyboxIntensity * ambientOcclusion;
	}
	const float3 lighting = ambient + directLighting;
	const float3 color = gLinearFogEnabled != 0u
		? ApplyLinearFog(lighting, worldPosition)
		: lighting;
	return float4(color, albedo.a);
}
