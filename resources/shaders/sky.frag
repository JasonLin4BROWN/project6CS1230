#version 330 core
// Background pass for the scene target: deep-space color plus a sun disc drawn in the
// direction of the directional light, so you can see where the sun (shadow caster) is.
// The disc is HDR (> bloom threshold), so the bloom pass gives it a glow for free.
in vec2 v_uv;

layout(location = 0) out vec4 fragColor;    // HDR color  -> SceneTarget color0
layout(location = 1) out vec4 fragNormal;   // "no surface" -> SceneTarget color1

uniform mat4  u_invViewProj;
uniform vec3  u_camPos;
uniform vec3  u_toSun;          // normalized, world space
uniform vec3  u_bgColor;
uniform vec3  u_sunColor;
uniform float u_sunCosRadius;   // cos of the disc's angular radius
uniform bool  u_showSun;

void main() {
    // World-space view ray through this pixel: unproject a point on the far plane.
    vec4 farPt = u_invViewProj * vec4(v_uv * 2.0 - 1.0, 1.0, 1.0);
    vec3 dir   = normalize(farPt.xyz / farPt.w - u_camPos);

    vec3 color = u_bgColor;
    if (u_showSun) {
        float c    = dot(dir, u_toSun);
        float edge = max(fwidth(c), 1e-5);                        // 1-pixel anti-aliased rim
        float disc = smoothstep(u_sunCosRadius - edge, u_sunCosRadius + edge, c);
        color = mix(color, u_sunColor, disc);
    }

    fragColor  = vec4(color, 1.0);
    fragNormal = vec4(0.0);
}
