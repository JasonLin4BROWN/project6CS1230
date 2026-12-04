#version 330 core
// ---- Shared vertex layout (see render/mesh.h) ----
// 0: position   1: normal   2: color   3: emissive (0..1 mask)
// 4-7: per-instance model matrix   8: per-instance tint (glVertexAttribDivisor = 1)
layout(location = 0) in vec3  a_position;
layout(location = 1) in vec3  a_normal;
layout(location = 2) in vec3  a_color;
layout(location = 3) in float a_emissive;
layout(location = 4) in mat4  a_instanceModel;
layout(location = 8) in vec4  a_instanceTint;

uniform bool u_instanced;     // false for the planet, true for props / lamps
uniform mat4 u_model;         // used when !u_instanced
uniform mat3 u_normalMatrix;  // inverse-transpose of mat3(u_model), computed on the CPU
uniform mat4 u_view;
uniform mat4 u_proj;
uniform mat4 u_lightSpace;

out vec3  v_worldPos;
out vec3  v_worldNormal;
out vec3  v_viewNormal;
out vec3  v_color;
out float v_emissive;
out vec4  v_lightSpacePos;

void main() {
    mat4 model = u_instanced ? a_instanceModel : u_model;
    vec4 tint  = u_instanced ? a_instanceTint  : vec4(1.0, 1.0, 1.0, 0.0);

    // [From Lab 10] inverse-transpose normal matrix.
    // Props are scaled non-uniformly (tall cylinders, flat cones), so normals need
    // the inverse-transpose (Lab 10 / Project 5). Per-instance, so it is done here.
    mat3 normalMatrix = u_instanced ? transpose(inverse(mat3(model))) : u_normalMatrix;
    vec3 n = normalize(normalMatrix * a_normal);

    vec4 world = model * vec4(a_position, 1.0);
    v_worldPos      = world.xyz;
    v_worldNormal   = n;
    v_viewNormal    = mat3(u_view) * n;
    v_color         = a_color * tint.rgb;
    v_emissive      = clamp(a_emissive + tint.a, 0.0, 1.0);
    v_lightSpacePos = u_lightSpace * world;

    gl_Position = u_proj * u_view * world;
}
