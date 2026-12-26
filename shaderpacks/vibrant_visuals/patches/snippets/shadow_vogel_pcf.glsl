
    // Vibrant Visuals 16-tap rotated Vogel-disk soft PCF shadow filter.
    // Fixes vanilla 1-tap noise, 16-tap/4 normalization bug, penumbra compression,
    // and cross-cascade atlas bleeding inside Hytale's 4-cascade shadow atlas.
    ivec2 vvTexSize = textureSize(uShadowMap, 0);
    vec2 vvTexel = 1.0 / vec2(vvTexSize);

    // Clamp every tap inside the active cascade tile of the horizontal atlas.
    float vvCascadeScale = 1.0 / float(CASCADE_COUNT);
    float vvMinU = float(cascadeId) * vvCascadeScale + vvTexel.x * 1.5;
    float vvMaxU = float(cascadeId + 1) * vvCascadeScale - vvTexel.x * 1.5;
    float vvMinV = vvTexel.y * 1.5;
    float vvMaxV = 1.0 - vvTexel.y * 1.5;

    // Slope-scaled depth bias: clean contact shadows without self-shadow acne.
    float vvBias = mix(-0.00022, -0.00007, clamp(abs(nDotL), 0.0, 1.0));
    float vvRefZ = uvw.z + vvBias;

    // Soft penumbra radius scales cleanly across cascades (tight near camera, softer afar).
    float vvRadiusTexels = mix(1.9, 3.2, float(cascadeId) / max(float(CASCADE_COUNT - 1), 1.0));
    vec2 vvRadius = vvTexel * vvRadiusTexels;

    // Shadow-space interleaved gradient rotation (works in both VS and FS; no screen crawl).
    float vvPhi = InterleavedGradientNoise(uvw.xy * vec2(vvTexSize)) * 6.2831853;

    const int VV_TAPS = 16;
    float vvLit = 0.0;
    float vvWeightSum = 0.0;
    for (int i = 0; i < VV_TAPS; i++)
    {
        float vvR;
        vec2 vvOff = VogelDiskOffset(i, vvPhi, vvR);
        // Slightly weight inner taps higher for crisp contact core with silky soft edges.
        float vvW = 1.0 - 0.35 * vvR;
        vec2 vvUV = clamp(uvw.xy + vvOff * vvRadius, vec2(vvMinU, vvMinV), vec2(vvMaxU, vvMaxV));

#if USE_MANUAL_MODE
        float vvSampleZ = texture(uShadowMap, vvUV).x;
        vvLit += ((vvSampleZ - vvBias) >= uvw.z ? 1.0 : 0.0) * vvW;
#else
        vvLit += texture(uShadowMap, vec3(vvUV, vvRefZ)) * vvW;
#endif
        vvWeightSum += vvW;
    }

    float vvAverage = vvLit / vvWeightSum;

    // Correct linear penumbra mapping (vanilla divides by (1 - SunShadowIntensity)).
    return mix(SunShadowIntensity, 1.0, vvAverage);
