#version 330 core
// 13-tap downsample
in vec2 v_uv;
out vec3 fragColor;

uniform sampler2D u_src;
uniform vec2  u_srcTexelSize;
uniform bool  u_prefilter;
uniform float u_threshold;
uniform float u_knee;

vec3 softThreshold(vec3 c) {
    float br   = max(c.r, max(c.g, c.b));
    float soft = clamp(br - u_threshold + u_knee, 0.0, 2.0 * u_knee);
    soft = soft * soft / (4.0 * u_knee + 1e-5);
    float contrib = max(soft, br - u_threshold) / max(br, 1e-5);
    return c * contrib;
}

float luma(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }

void main() {
    float x = u_srcTexelSize.x;
    float y = u_srcTexelSize.y;

    vec3 a = texture(u_src, v_uv + vec2(-2*x,  2*y)).rgb;
    vec3 b = texture(u_src, v_uv + vec2( 0,    2*y)).rgb;
    vec3 c = texture(u_src, v_uv + vec2( 2*x,  2*y)).rgb;
    vec3 d = texture(u_src, v_uv + vec2(-2*x,  0  )).rgb;
    vec3 e = texture(u_src, v_uv).rgb;
    vec3 f = texture(u_src, v_uv + vec2( 2*x,  0  )).rgb;
    vec3 g = texture(u_src, v_uv + vec2(-2*x, -2*y)).rgb;
    vec3 h = texture(u_src, v_uv + vec2( 0,   -2*y)).rgb;
    vec3 i = texture(u_src, v_uv + vec2( 2*x, -2*y)).rgb;
    vec3 j = texture(u_src, v_uv + vec2(-x,    y  )).rgb;
    vec3 k = texture(u_src, v_uv + vec2( x,    y  )).rgb;
    vec3 l = texture(u_src, v_uv + vec2(-x,   -y  )).rgb;
    vec3 m = texture(u_src, v_uv + vec2( x,   -y  )).rgb;

    // 5 overlapping 2x2 boxes; weights 0.125 x4 + 0.5 = 1 (energy preserving).
    vec3  box[5] = vec3[5]((a + b + d + e) * 0.25, (b + c + e + f) * 0.25,
                           (d + e + g + h) * 0.25, (e + f + h + i) * 0.25,
                           (j + k + l + m) * 0.25);
    float w[5]   = float[5](0.125, 0.125, 0.125, 0.125, 0.5);

    vec3  down = vec3(0.0);
    if (u_prefilter) {
        // Karis average: weight each box by 1 / (1 + luma), then renormalize.
        float wsum = 0.0;
        for (int n = 0; n < 5; ++n) {
            float kw = w[n] / (1.0 + luma(box[n]));
            down += box[n] * kw;
            wsum += kw;
        }
        down = softThreshold(down / max(wsum, 1e-5));
    } else {
        for (int n = 0; n < 5; ++n) down += box[n] * w[n];
    }
    fragColor = max(down, vec3(0.0));
}
