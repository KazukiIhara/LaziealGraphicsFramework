#pragma once

namespace LGF::Math {

	inline constexpr float EPSILON = 1.0e-6f;

	inline constexpr float PI = 3.14159265358979323846f;
	inline constexpr float TWO_PI = PI * 2.0f;
	inline constexpr float HALF_PI = PI * 0.5f;

	inline constexpr float DEG_TO_RAD = PI / 180.0f;
	inline constexpr float RAD_TO_DEG = 180.0f / PI;

	/// <summary>度からラジアンに変換する。</summary>
	constexpr float ToRadians(float degrees) {
		return degrees * DEG_TO_RAD;
	}

	/// <summary>ラジアンから度に変換する。</summary>
	constexpr float ToDegrees(float radians) {
		return radians * RAD_TO_DEG;
	}

}