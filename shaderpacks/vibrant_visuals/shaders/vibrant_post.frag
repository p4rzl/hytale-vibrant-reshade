#version 410 core

in vec2 vTexCoord;
out vec4 fragColor;

uniform sampler2D uSceneTex;
uniform sampler2D uBloomTex;
uniform vec2 uInvResolution;
uniform vec2 uBloomInvResolution;

uniform int uEnabled;
uniform int uBloomEnabled;
uniform float uBloomStrength;
uniform float uTonemapStrength;
uniform float uExposure;
uniform float uContrast;
uniform float uVibrance;
uniform float uSaturation;
uniform float uWarmHighlights;
uniform float uCoolShadows;
uniform float uSharpness;
uniform float uMicroContrast;
uniform float uShadowDepth;
uniform float uVignette;
uniform float uDither;
uniform float uQualityScale; // 1.0 = full quality, 0.0..0.99 = adaptive throttle

float luma709(vec3 c) {
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

// Fast ACES Narkowicz approximation (branchless, ALU-friendly on AMD RDNA2).
vec3 acesFilm(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

// Lightweight sRGB <-> linear helpers so grading acts cleanly on scene light.
vec3 srgbToLinear(vec3 c) {
    return pow(max(c, vec3(0.0)), vec3(2.2));
}

vec3 linearToSrgb(vec3 c) {
    return pow(max(c, vec3(0.0)), vec3(1.0 / 2.2));
}

// 9-tap tent blur over half-resolution bloom texture (wide silky glow, very cheap).
vec3 sampleBloomTent(vec2 uv) {
    vec2 d = uBloomInvResolution * mix(1.0, 1.85, uQualityScale);
    vec3 sum = texture(uBloomTex, uv).rgb * 4.0;
    sum += texture(uBloomTex, uv + vec2(-d.x,  0.0)).rgb * 2.0;
    sum += texture(uBloomTex, uv + vec2( d.x,  0.0)).rgb * 2.0;
    sum += texture(uBloomTex, uv + vec2( 0.0, -d.y)).rgb * 2.0;
    sum += texture(uBloomTex, uv + vec2( 0.0,  d.y)).rgb * 2.0;
    sum += texture(uBloomTex, uv + vec2(-d.x, -d.y)).rgb;
    sum += texture(uBloomTex, uv + vec2( d.x, -d.y)).rgb;
    sum += texture(uBloomTex, uv + vec2(-d.x,  d.y)).rgb;
    sum += texture(uBloomTex, uv + vec2( d.x,  d.y)).rgb;
    return sum * (1.0 / 16.0);
}

// AMD FidelityFX RCAS-inspired local contrast-adaptive sharpening.
vec3 applyRcas(vec2 uv, vec3 center, float sharpness) {
    vec3 n = texture(uSceneTex, uv + vec2( 0.0, -uInvResolution.y)).rgb;
    vec3 s = texture(uSceneTex, uv + vec2( 0.0,  uInvResolution.y)).rgb;
    vec3 e = texture(uSceneTex, uv + vec2( uInvResolution.x,  0.0)).rgb;
    vec3 w = texture(uSceneTex, uv + vec2(-uInvResolution.x,  0.0)).rgb;

    float lC = luma709(center);
    float lN = luma709(n);
    float lS = luma709(s);
    float lE = luma709(e);
    float lW = luma709(w);

    float mn = min(lC, min(min(lN, lS), min(lE, lW)));
    float mx = max(lC, max(max(lN, lS), max(lE, lW)));

    // Suppress ringing on extreme high-contrast silhouettes (UI text, thin leaves).
    float amp = clamp(min(mn, 1.0 - mx) / max(mx, 1e-4), 0.0, 1.0);
    amp = sqrt(amp);
    float weight = -amp * (sharpness * 0.22);

    vec3 sharp = (center + weight * (n + s + e + w)) / max(1.0 + 4.0 * weight, 1e-4);
    return clamp(sharp, vec3(0.0), vec3(4.0));
}

// Local clarity / micro-contrast using a wide clamped ring (reveals block/bark/stone detail
// without dark halos around high-contrast edges).
vec3 applyMicroContrast(vec2 uv, vec3 center, float amount) {
    vec2 r = uInvResolution * 2.5;
    vec3 blur = (
        texture(uSceneTex, uv + vec2(-r.x, -r.y)).rgb +
        texture(uSceneTex, uv + vec2( r.x, -r.y)).rgb +
        texture(uSceneTex, uv + vec2(-r.x,  r.y)).rgb +
        texture(uSceneTex, uv + vec2( r.x,  r.y)).rgb
    ) * 0.25;
    vec3 detail = clamp(center - blur, vec3(-0.18), vec3(0.18));
    // Protect bright speculars and deep blacks from clipping.
    float midMask = smoothstep(0.03, 0.22, luma709(center)) * (1.0 - smoothstep(0.78, 0.98, luma709(center)));
    return clamp(center + detail * (amount * midMask), vec3(0.0), vec3(4.0));
}

// Interleaved gradient noise for clean triangular dithering (kills sky banding).
float interleavedGradientNoise(vec2 px) {
    return fract(52.9829189 * fract(dot(px, vec2(0.06711056, 0.00583715))));
}

void main() {
    vec4 srcSample = texture(uSceneTex, vTexCoord);
    vec3 raw = max(srcSample.rgb, vec3(0.0));

    if (uEnabled == 0) {
        fragColor = vec4(raw, srcSample.a);
        return;
    }

    // Optional RCAS sharpening + local micro-contrast prior to grading
    // (auto-skipped under heavy adaptive throttle).
    float effSharp = uSharpness * step(0.35, uQualityScale);
    vec3 color = (effSharp > 0.001) ? applyRcas(vTexCoord, raw, effSharp) : raw;
    float effMicro = uMicroContrast * step(0.50, uQualityScale);
    if (effMicro > 0.001) {
        color = applyMicroContrast(vTexCoord, color, effMicro);
    }

    // Move into linear light for physically clean bloom, exposure, and tone mapping.
    vec3 lin = srgbToLinear(color) * uExposure;

    if (uBloomEnabled != 0 && uBloomStrength > 0.001 && uQualityScale > 0.20) {
        vec3 bloom = sampleBloomTent(vTexCoord);
        // Scale down bloom subtly as adaptive quality throttles if needed.
        float bScale = uBloomStrength * smoothstep(0.15, 0.75, uQualityScale);
        lin += srgbToLinear(bloom) * bScale;
    }

    // Blend ACES filmic curve with linear identity so dark caves stay readable.
    vec3 mapped = acesFilm(lin);
    lin = mix(clamp(lin, 0.0, 1.0), mapped, clamp(uTonemapStrength, 0.0, 1.0));

    // Return to perceptual sRGB for intuitive artistic color grading.
    vec3 col = linearToSrgb(lin);

    // Subtle filmic S-curve contrast centered on mid-grey + dimensional shadow toe.
    float mid = 0.46;
    col = clamp((col - mid) * uContrast + mid, 0.0, 1.0);
    if (uShadowDepth > 0.001) {
        float l = luma709(col);
        float toe = smoothstep(0.0, 0.42, l);
        float deepen = mix(1.0 - uShadowDepth * 0.35, 1.0, toe);
        col *= mix(1.0, deepen, smoothstep(0.02, 0.10, l));
    }

    // Vibrant Visuals warm-sun / cool-shadow split-toning.
    float lum = luma709(col);
    float shadowMask = pow(1.0 - lum, 2.0) * smoothstep(0.0, 0.14, lum);
    float hiMask = pow(lum, 1.6);
    col += shadowMask * uCoolShadows * vec3(-0.08, 0.01, 0.14);
    col += hiMask * uWarmHighlights * vec3(0.14, 0.06, -0.08);
    col = clamp(col, 0.0, 1.0);

    // Perceptual vibrance: boosts muted hues while protecting saturated colors.
    float mx = max(col.r, max(col.g, col.b));
    float mn = min(col.r, min(col.g, col.b));
    float sat = mx - mn;
    float lum2 = luma709(col);
    float vibranceAmt = uVibrance * (1.0 - sat * 0.85);
    col = mix(vec3(lum2), col, 1.0 + vibranceAmt);
    col = mix(vec3(luma709(col)), col, uSaturation);
    col = clamp(col, 0.0, 1.0);

    // Gentle atmospheric vignette (keeps HUD edges legible).
    if (uVignette > 0.001) {
        vec2 centered = vTexCoord - 0.5;
        float dist2 = dot(centered, centered);
        float vig = 1.0 - smoothstep(0.28, 0.92, dist2 * 1.45) * uVignette;
        col *= vig;
    }

    // +/- 0.5 LSB dithering removes 8-bit sky/fog gradient banding.
    if (uDither > 0.001) {
        float n1 = interleavedGradientNoise(gl_FragCoord.xy);
        float n2 = interleavedGradientNoise(gl_FragCoord.xy + vec2(17.0, 31.0));
        col += ((n1 + n2 - 1.0) / 255.0) * uDither;
        col = clamp(col, 0.0, 1.0);
    }

    fragColor = vec4(col, srcSample.a);
}
