#version 410 core

in vec2 vTexCoord;
out vec4 fragColor;

uniform sampler2D uSceneTex;
uniform vec2 uInvResolution;
uniform float uBloomThreshold;

float luma709(vec3 c) {
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

// Karis weighting suppresses single-pixel fireflies from sharp specular glints.
vec3 karisSample(vec2 uv) {
    vec3 c = max(texture(uSceneTex, uv).rgb, vec3(0.0));
    float l = luma709(c);
    float w = 1.0 / (1.0 + l);
    return c * w;
}

void main() {
    vec2 o = uInvResolution * 1.25;

    // 5-tap energy-weighted downsample for stable soft bloom.
    vec3 c0 = karisSample(vTexCoord);
    vec3 c1 = karisSample(vTexCoord + vec2(-o.x, -o.y));
    vec3 c2 = karisSample(vTexCoord + vec2( o.x, -o.y));
    vec3 c3 = karisSample(vTexCoord + vec2(-o.x,  o.y));
    vec3 c4 = karisSample(vTexCoord + vec2( o.x,  o.y));

    vec3 avg = c0 * 0.4 + (c1 + c2 + c3 + c4) * 0.15;
    float lum = luma709(avg);

    // Smooth soft-knee threshold around uBloomThreshold (no hard ring artifacts).
    float knee = 0.35;
    float soft = clamp(lum - uBloomThreshold + knee, 0.0, 2.0 * knee);
    soft = (soft * soft) / max(4.0 * knee, 1e-4);
    float contribution = max(soft, lum - uBloomThreshold) / max(lum, 1e-4);

    // Gentle sunlit golden bias on bright emissives and sky highlights.
    vec3 glow = avg * max(contribution, 0.0);
    glow *= mix(vec3(1.0), vec3(1.06, 1.01, 0.94), smoothstep(0.65, 1.35, lum));

    fragColor = vec4(clamp(glow, vec3(0.0), vec3(4.0)), 1.0);
}
