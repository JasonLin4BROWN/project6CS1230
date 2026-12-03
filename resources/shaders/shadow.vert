#version 330 core
// Depth-only pass from the sun. Same vertex layout as toon.vert so the
// asteroid VAO and instanced prop VAOs can be reused unchanged.
layout(location = 0) in vec3 a_position;
layout(location = 4) in mat4 a_instanceModel;   // locations 4,5,6,7

uniform bool u_instanced;
uniform mat4 u_model;
uniform mat4 u_lightSpace;

void main() {
    mat4 model = u_instanced ? a_instanceModel : u_model;
    gl_Position = u_lightSpace * model * vec4(a_position, 1.0);
}
