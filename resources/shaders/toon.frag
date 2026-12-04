#version 330 core
in vec3  v_worldPos;
in vec3  v_worldNormal;
in vec3  v_viewNormal;
in vec3  v_color;
in float v_emissive;
in vec4  v_lightSpacePos;

layout(location = 0) out vec4 fragColor;    // HDR color  -> SceneTarget color0
layout(location = 1) out vec4 fragNormal;   // view normal -> SceneTarget color1

// Camera + sun (directional, casts the shadow map)
uniform vec3 u_camPos;
uniform vec3 u_lightDir;          // direction light travels (sun -> scene), normalized
uniform vec3 u_lightColor;
uniform vec3 u_ambientColor;

// [From Project 5] point light struct.
// Point lights (same struct + attenuation formula as Project 5's default.frag).
// They light the scene but do not cast shadows; only the sun has a shadow map.
const int MAX_LIGHTS = 8;         // must match TestScene::kMaxLights
struct PointLight {
    vec3 position;
    vec3 color;
    vec3 attenuation;             // (c1, c2, c3): f_att = min(1, 1 / (c1 + c2 d + c3 d^2))
};
uniform PointLight u_pointLights[MAX_LIGHTS];
uniform int u_numPointLights;

// Toon controls
uniform int   u_toonBands;        // 2..4 looks best
uniform vec3  u_rimColor;         // neon accent
uniform float u_rimPower;         // ~3
uniform float u_rimStrength;
uniform float u_emissiveStrength; // > 1 so lamps bloom

// Shadows
uniform sampler2D u_shadowMap;
uniform bool  u_shadowsEnabled;
uniform int   u_pcfRadius;        // 0 = hard shadows, 1 = 3x3, 2 = 5x5 ...
uniform float u_shadowBiasMin;
uniform float u_shadowBiasSlope;

// PCF over a (2r+1)^2 neighbourhood. Returns 1 = lit, 0 = fully shadowed.
// Ng is the true (faceted) surface normal: a face that points away from the sun
// is in shadow by definition, and comparing it against its own depth in the map
// is what causes acne / hatching along the terminator of low-poly meshes.
float shadowFactor(vec3 N, vec3 Ng, vec3 L) {
    if (!u_shadowsEnabled) return 1.0;
    if (dot(Ng, L) <= 0.0) return 0.0;

    vec3 proj = v_lightSpacePos.xyz / v_lightSpacePos.w;
    proj = proj * 0.5 + 0.5;                       // NDC -> [0,1]
    if (proj.z > 1.0) return 1.0;                  // beyond light far plane

    // Slope-scaled bias: surfaces at grazing angles to the sun need more.
    float bias  = max(u_shadowBiasSlope * (1.0 - dot(N, L)), u_shadowBiasMin);
    vec2 texel  = 1.0 / vec2(textureSize(u_shadowMap, 0));
    int r = max(u_pcfRadius, 0);
    float lit = 0.0;
    for (int x = -r; x <= r; ++x)
        for (int y = -r; y <= r; ++y) {
            float closest = texture(u_shadowMap, proj.xy + vec2(x, y) * texel).r;
            lit += (proj.z - bias > closest) ? 0.0 : 1.0;
        }
    float taps = float((2 * r + 1) * (2 * r + 1));
    return lit / taps;
}

// Quantize [0,1] into bands with a 1-pixel anti-aliased edge between them.
float toonRamp(float x) {
    float bands  = float(max(u_toonBands, 1));
    float scaled = clamp(x, 0.0, 1.0) * bands;
    float w      = max(fwidth(scaled), 1e-4);
    float band   = floor(scaled) + smoothstep(1.0 - w, 1.0, fract(scaled));
    return clamp(band / bands, 0.0, 1.0);
}

// [From Project 5] point-light distance attenuation min(1, 1/(c1 + c2 d + c3 d^2)).
float distanceAttenuation(vec3 c, float d) {
    // max() guards against all-zero coefficients (division by zero)
    return min(1.0, 1.0 / max(c.x + c.y * d + c.z * d * d, 1e-6));
}

void main() {
    vec3 N = normalize(v_worldNormal);
    vec3 L = normalize(-u_lightDir);
    vec3 V = normalize(u_camPos - v_worldPos);

    // Geometric normal from screen-space derivatives (computed before any branching).
    vec3 Ng = normalize(cross(dFdx(v_worldPos), dFdy(v_worldPos)));
    if (dot(Ng, V) < 0.0) Ng = -Ng;    // we only see front faces: make it face the camera

    // Sun: diffuse * shadow go through the SAME ramp -> shadows become a clean band.
    float NdotL  = max(dot(N, L), 0.0);
    float shadow = shadowFactor(N, Ng, L);
    float toon   = toonRamp(NdotL * shadow);
    vec3 lighting = u_ambientColor + u_lightColor * toon;

    // Point lights, also toon-ramped.
    for (int i = 0; i < min(u_numPointLights, MAX_LIGHTS); ++i) {
        vec3  toLight = u_pointLights[i].position - v_worldPos;
        float d   = max(length(toLight), 1e-6);
        float att = distanceAttenuation(u_pointLights[i].attenuation, d);
        float ndl = max(dot(N, toLight / d), 0.0);
        lighting += u_pointLights[i].color * toonRamp(ndl * att);
    }

    vec3 color = v_color * lighting;

    // Rim light: hard-edged fresnel in a neon color (Star Birds glow edge).
    float rimRaw = pow(1.0 - max(dot(N, V), 0.0), u_rimPower);
    float rimW   = max(fwidth(rimRaw), 1e-4);
    float rim    = smoothstep(0.5 - rimW, 0.5 + rimW, rimRaw);
    color += u_rimColor * rim * u_rimStrength * (0.35 + 0.65 * toon);

    // Emissive (lamps) ignores lighting; HDR (> 1) so it blooms.
    color = mix(color, v_color * u_emissiveStrength, v_emissive);

    fragColor  = vec4(color, 1.0);
    fragNormal = vec4(normalize(v_viewNormal), 1.0);
}
