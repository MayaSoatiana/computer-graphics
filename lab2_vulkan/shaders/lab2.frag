#version 450

layout(std140, set = 0, binding = 0) uniform UniformBufferObject {
    mat4 model;
    mat4 view;
    mat4 projection;
    vec4 camera_position;
    vec4 camera_forward;
    vec4 light_direction;
    vec4 light_color;
    vec4 ambient_light;
    vec4 albedo;
    vec4 specular;
} ubo;

layout(location = 0) in vec3 world_position;
layout(location = 1) in vec3 world_normal;
layout(location = 2) in vec3 vertex_color;
layout(location = 0) out vec4 out_color;

vec3 safeNormalize(vec3 v) {
    return v * inversesqrt(max(dot(v, v), 1e-12));
}

void main() {
    vec3 N = safeNormalize(world_normal);
    // light_direction stores the direction of rays, so L points the other way.
    vec3 L = safeNormalize(-ubo.light_direction.xyz);
    vec3 V = ubo.camera_position.w > 0.5
        ? safeNormalize(-ubo.camera_forward.xyz)
        : safeNormalize(ubo.camera_position.xyz - world_position);
    vec3 H = safeNormalize(L + V);
    vec3 base = ubo.albedo.rgb * mix(vec3(1.0), vertex_color, ubo.albedo.w);
    vec3 radiance = ubo.light_color.rgb * ubo.light_color.w;

    // Blinn-Phong: ambient + Lambert diffuse + half-vector specular.
    float ndotl = max(dot(N, L), 0.0);
    float highlight = ndotl > 0.0 && dot(N, V) > 0.0
        ? pow(max(dot(N, H), 0.0), max(ubo.specular.w, 1.0)) : 0.0;
    vec3 ambient = base * ubo.ambient_light.rgb * ubo.ambient_light.w;
    vec3 diffuse = base * radiance * ndotl;
    vec3 specular = ubo.specular.rgb * radiance * highlight;
    out_color = vec4(ambient + diffuse + specular, 1.0);
}
