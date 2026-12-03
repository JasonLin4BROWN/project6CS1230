#version 330 core
// Final composite + debug views.
// Order: scene + bloom -> exposure -> tonemap -> gamma.
// (Chobe's post-processing - outlines, color grading - plugs in here for Project 7.)
in vec2 v_uv;
out vec4 fragColor;

uniform sampler2D u_scene;      // HDR color
uniform sampler2D u_bloom;
uniform sampler2D u_depth;
uniform sampler2D u_normal;
uniform sampler2D u_shadowMap;

uniform bool  u_bloomEnabled;
uniform float u_bloomStrength;  // ~0.04 - 0.3
uniform float u_exposure;       // ~1.0
uniform int   u_tonemapper;     // 0 = ACES, 1 = Reinhard
uniform int   u_debugView;      // 0 final, 1 depth, 2 normals, 3 bloom, 4 shadow map
uniform float u_near;
uniform float u_far;

float linearizeDepth(float d) {
    float z = d * 2.0 - 1.0;
    return (2.0 * u_near * u_far) / (u_far + u_near - z * (u_far - u_near));
}

// Narkowicz 2015 ACES approximation
vec3 acesFilm(vec3 x) {
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main() {
    if (u_debugView == 1) {
        // Linear eye-space depth remapped so near -> black, far (and background) -> white.
        float z = linearizeDepth(texture(u_depth, v_uv).r);
        float d = clamp((z - u_near) / max(u_far - u_near, 1e-5), 0.0, 1.0);
        fragColor = vec4(vec3(d), 1.0); return;
    }
    if (u_debugView == 2) {
        fragColor = vec4(texture(u_normal, v_uv).xyz * 0.5 + 0.5, 1.0); return;
    }
    if (u_debugView == 4) {
        // The shadow map is square: letterbox it instead of stretching it to the window.
        vec2 size = vec2(textureSize(u_scene, 0));
        vec2 uv = vec2((v_uv.x - 0.5) * size.x / size.y + 0.5, v_uv.y);
        bool inside = all(greaterThanEqual(uv, vec2(0.0))) && all(lessThanEqual(uv, vec2(1.0)));
        fragColor = vec4(inside ? vec3(texture(u_shadowMap, uv).r) : vec3(0.0), 1.0); return;
    }

    vec3 hdr   = texture(u_scene, v_uv).rgb;
    vec3 bloom = texture(u_bloom, v_uv).rgb;
    if (u_debugView == 3) hdr = vec3(0.0);
    if (u_bloomEnabled || u_debugView == 3) hdr += bloom * u_bloomStrength;

    hdr *= u_exposure;
    vec3 ldr = (u_tonemapper == 0) ? acesFilm(hdr) : hdr / (hdr + 1.0);
    ldr = pow(ldr, vec3(1.0 / 2.2));
    fragColor = vec4(ldr, 1.0);
}
