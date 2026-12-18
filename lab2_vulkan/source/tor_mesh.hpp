#pragma once

#include "math.hpp"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace tor_mesh {

struct Vertex {
    math::Vec3 position;
    math::Vec3 color;
    math::Vec3 normal;
};

constexpr uint32_t major_segments = 48;
constexpr uint32_t minor_segments = 24;
constexpr float major_radius = 0.72f;
constexpr float minor_radius = 0.30f;
static_assert(major_segments * minor_segments <= 65536);

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<uint16_t> indices;
};

// Task 5: RGB from local coordinates, mapped to [0.15, 1].
inline math::Vec3 proceduralColor(const math::Vec3& p) {
    const auto channel = [](float coord, float extent) {
        return 0.15f + 0.85f * std::clamp(0.5f * (coord / extent + 1.0f), 0.0f, 1.0f);
    };
    constexpr float outer = major_radius + minor_radius;
    return {channel(p.x, outer), channel(p.y, outer), channel(p.z, minor_radius)};
}

// Torus around Z: u goes around the ring, v goes around the tube.
inline Mesh generate() {
    Mesh mesh;
    mesh.vertices.reserve(major_segments * minor_segments);
    mesh.indices.reserve(major_segments * minor_segments * 6);
    for (uint32_t i = 0; i < major_segments; ++i) {
        const float u = 2.0f * math::pi * float(i) / float(major_segments);
        for (uint32_t j = 0; j < minor_segments; ++j) {
            const float v = 2.0f * math::pi * float(j) / float(minor_segments);
            const float rho = major_radius + minor_radius * std::cos(v);
            const math::Vec3 p = {rho * std::cos(u), rho * std::sin(u), minor_radius * std::sin(v)};
            // Unit outward normal: (position - center of tube) / minor_radius.
            const math::Vec3 n = {std::cos(u) * std::cos(v),
                                  std::sin(u) * std::cos(v), std::sin(v)};
            mesh.vertices.push_back({p, proceduralColor(p), n});
        }
    }

    const auto index = [](uint32_t i, uint32_t j) {
        // Wrap both angles; share vertices across the seams.
        return static_cast<uint16_t>((i % major_segments) * minor_segments + (j % minor_segments));
    };
    for (uint32_t i = 0; i < major_segments; ++i) {
        for (uint32_t j = 0; j < minor_segments; ++j) {
            const auto a = index(i, j);
            const auto b = index(i + 1, j);
            const auto c = index(i + 1, j + 1);
            const auto d = index(i, j + 1);
            // Counter-clockwise from the outside (du cross dv points outward).
            mesh.indices.insert(mesh.indices.end(), {a, b, c, a, c, d});
        }
    }
    return mesh;
}

} // namespace tor_mesh
