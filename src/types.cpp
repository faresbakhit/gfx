module;
#include <climits>
export module gfx.types;

import gfx.vec;
import gfx.mat;

import std;

export namespace gfx {
inline namespace types {
static_assert(CHAR_BIT == 8);
static_assert(sizeof(int) == 4);
static_assert(sizeof(float) == 4);
static_assert(sizeof(double) == 8);
static_assert(std::same_as<int, std::int32_t>);

using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using usize = std::size_t;
using i8 = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;
using f32 = float;
using f64 = double;

using vec2 = vec2_t<f32>;
using vec3 = vec3_t<f32>;
using vec4 = vec4_t<f32>;

using dvec2 = vec2_t<f64>;
using dvec3 = vec3_t<f64>;
using dvec4 = vec4_t<f64>;

using bvec2 = vec2_t<bool>;
using bvec3 = vec3_t<bool>;
using bvec4 = vec4_t<bool>;

using ivec2 = vec2_t<i32>;
using ivec3 = vec3_t<i32>;
using ivec4 = vec4_t<i32>;

using ivec2 = vec2_t<i32>;
using ivec3 = vec3_t<i32>;
using ivec4 = vec4_t<i32>;

using uvec2 = vec2_t<u32>;
using uvec3 = vec3_t<u32>;
using uvec4 = vec4_t<u32>;

using mat4 = mat4_t<f32>;
using dmat4 = mat4_t<f64>;

using rgba32 = vec4_t<u8>;

using time_point = std::chrono::steady_clock::time_point;
} // namespace types
} // namespace gfx
