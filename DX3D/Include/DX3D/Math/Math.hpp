#pragma once

#include <cmath>

namespace dx3d {
	
	constexpr float PI = 3.14159265f;
	constexpr double PI_D = 3.1415926535897932;

	template <typename T>
	constexpr auto sq(const T& x) noexcept {
		return x * x;
	}

	template<typename T>
	T WrapAngle(T angle) noexcept {
		angle = std::fmod(angle + (T)PI_D, (T)2.0 * (T)PI_D);
		angle = (angle < 0) ? angle + (T)2.0 * (T)PI_D : angle;
		return angle - (T)PI_D;
	}

	template<typename T>
	constexpr T Interpolate(const T& src, const T& dst, float alpha) noexcept {
		return src + (dst - src) * alpha;
	}

	template<typename T>
	constexpr T ToRad(T deg) noexcept {
		return deg * PI / (T)180.0;
	}

	template<typename T>
	constexpr T Gauss(T x, T sigma) noexcept {
		const auto ss = sq(sigma);
		return ((T)1.0 / sqrt((T)2.0 * (T)PI_D * ss)) * exp(-sq(x) / ((T)2.0 * ss));
	}
} // namespace dx3d
