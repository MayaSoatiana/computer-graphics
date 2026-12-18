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

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_color;
layout(location = 2) in vec3 in_normal;

layout(location = 0) out vec3 world_position;
layout(location = 1) out vec3 world_normal;
layout(location = 2) out vec3 vertex_color;

void main() {
    vec4 world = ubo.model * vec4(in_position, 1.0);
    world_position = world.xyz;
    // Inverse transpose keeps normals perpendicular even with non-uniform scaling.
    world_normal = transpose(inverse(mat3(ubo.model))) * in_normal;
    vertex_color = in_color;
    gl_Position = ubo.projection * ubo.view * world;
}
