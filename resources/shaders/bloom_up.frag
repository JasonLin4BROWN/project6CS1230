#version 330 core
// 3x3 tent upsample; blended additively onto the next larger mip.
in vec2 v_uv;
out vec3 fragColor;

uniform sampler2D u_src;
uniform float u_filterRadius;

void main() {
    float x = u_filterRadius;
    float y = u_filterRadius;

    vec3 a = texture(u_src, v_uv + vec2(-x,  y)).rgb;
    vec3 b = texture(u_src, v_uv + vec2( 0,  y)).rgb;
    vec3 c = texture(u_src, v_uv + vec2( x,  y)).rgb;
    vec3 d = texture(u_src, v_uv + vec2(-x,  0)).rgb;
    vec3 e = texture(u_src, v_uv).rgb;
    vec3 f = texture(u_src, v_uv + vec2( x,  0)).rgb;
    vec3 g = texture(u_src, v_uv + vec2(-x, -y)).rgb;
    vec3 h = texture(u_src, v_uv + vec2( 0, -y)).rgb;
    vec3 i = texture(u_src, v_uv + vec2( x, -y)).rgb;

    vec3 up = e * 4.0 + (b + d + f + h) * 2.0 + (a + c + g + i);
    fragColor = up / 16.0;
}
