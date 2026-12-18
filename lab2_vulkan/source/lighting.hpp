#pragma once
#include "math.hpp"
#include <cstddef>

namespace lighting {
// Every member starts at a 16-byte boundary, as in GLSL std140.
struct alignas(16) UniformBufferObject {
    math::Mat4 model;
    math::Mat4 view;
    math::Mat4 projection;
    math::Vec4 camera_position; // xyz, w = 1 for orthographic projection
    math::Vec4 camera_forward;  // xyz, camera viewing direction
    math::Vec4 light_direction; // xyz, direction in which light rays travel
    math::Vec4 light_color;     // rgb, w = intensity
    math::Vec4 ambient_light;   // rgb, w = intensity
    math::Vec4 albedo;          // rgb, w = use procedural vertex colors (0 or 1)
    math::Vec4 specular;        // rgb, w = shininess exponent
};
static_assert(sizeof(math::Mat4) == 64 && sizeof(math::Vec4) == 16);
static_assert(offsetof(UniformBufferObject, camera_position) == 192);
static_assert(offsetof(UniformBufferObject, specular) == 288);
static_assert(sizeof(UniformBufferObject) == 304);

struct CameraBasis { math::Vec3 forward, up; };
inline CameraBasis cameraBasis(float yaw_deg, float pitch_deg, float roll_deg) {
    const auto r = math::rotationY(-math::radians(yaw_deg)) *
                   math::rotationX(math::radians(pitch_deg)) *
                   math::rotationZ(math::radians(roll_deg));
    return {{-r.m[2][0], -r.m[2][1], -r.m[2][2]},
            { r.m[1][0],  r.m[1][1],  r.m[1][2]}};
}

// Unit direction of parallel light rays; no position or distance attenuation.
inline math::Vec3 rayDirection(float yaw_deg, float pitch_deg) {
    return cameraBasis(yaw_deg, pitch_deg, 0.0f).forward;
}
} // namespace lighting
