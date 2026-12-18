// SPDX-License-Identifier: MIT
#ifndef PULSO_ART_GEOMETRY_HPP
#define PULSO_ART_GEOMETRY_HPP
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>

namespace pulso::art {
// The editors and Common's picker share this centered, y-up viewport.
// Each three consecutive vertices form one projected triangle. Color is ABGR.
inline constexpr int W = 604, H = 376;
struct Vertex {
    float x, y, z;
    std::uint32_t color;
};
static_assert(sizeof(Vertex) == 16);

struct Vec3 {
    float x, y, z;
    Vec3 operator+(Vec3 b) const { return {x+b.x, y+b.y, z+b.z}; }
    Vec3 operator-(Vec3 b) const { return {x-b.x, y-b.y, z-b.z}; }
    Vec3 operator*(float k) const { return {x*k, y*k, z*k}; }
    Vec3 cross(Vec3 b) const { return {y*b.z-z*b.y, z*b.x-x*b.z, x*b.y-y*b.x}; }
    Vec3 unit() const { return *this * (1/std::sqrt(x*x+y*y+z*z+1e-12f)); }
};
} // namespace pulso::art

#endif // PULSO_ART_GEOMETRY_HPP
