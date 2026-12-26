
    // Vibrant Visuals fluffy sunlit volumetric-style FBM cumulus clouds.
    // Replaces Hytale's high-cutoff flat layers so clouds stretch gracefully from
    // near the horizon across the zenith and reflect realistically inside water SSR.
    vec3 vvDir = normalize(fragSpherePosition);
    if (vvDir.y <= 0.015) discard;

    // Sample original cloud tint/offset from Hytale's weather system (auto night/sunset/storm tint!).
    vec4 vvTint = (uCloudsTextureCount > 0) ? uColors[0] : vec4(1.0);
    float vvDrift = (uCloudsTextureCount > 0) ? uUVOffsets[0] : 0.0;

    // Project view ray onto a gently curved high-altitude cloud canopy.
    vec2 vvPlane = vvDir.xz / (vvDir.y + 0.19);
    vec2 vvWind = vec2(vvDrift * 1.4, vvDrift * 0.45);
    vec2 vvUV = vvPlane * 0.82 + vvWind;

    // Inline fast hash + smooth value noise (zero extra texture binds).
    // Two gentle domain-warp octaves produce organic fluffy billowing puffs.
    vec2 p = vvUV;
    float vvBase = 0.0;
    float vvAmp = 0.52;
    mat2 vvRot = mat2(0.80, -0.60, 0.60, 0.80);

    // 5-octave FBM cumulus density.
    for (int i = 0; i < 5; i++)
    {
        vec2 ip = floor(p);
        vec2 fp = fract(p);
        fp = fp * fp * (3.0 - 2.0 * fp);
        float a = fract(sin(dot(ip, vec2(127.1, 311.7))) * 43758.5453);
        float b = fract(sin(dot(ip + vec2(1.0, 0.0), vec2(127.1, 311.7))) * 43758.5453);
        float c = fract(sin(dot(ip + vec2(0.0, 1.0), vec2(127.1, 311.7))) * 43758.5453);
        float d = fract(sin(dot(ip + vec2(1.0, 1.0), vec2(127.1, 311.7))) * 43758.5453);
        float n = mix(mix(a, b, fp.x), mix(c, d, fp.x), fp.y);
        vvBase += n * vvAmp;
        // Subtle billowing shear per octave.
        p = vvRot * p * 2.06 + vec2(3.7, 1.9);
        vvAmp *= 0.50;
    }

    // Soften cloud coverage nicely (airy fair-weather puffs matching the reference look).
    float vvCoverage = 0.48;
    float vvDensity = smoothstep(vvCoverage - 0.14, vvCoverage + 0.34, vvBase);

    // 1-tap directional self-shadowing (creamy sunlit tops vs soft periwinkle undersides).
    vec2 sp = vvUV + vec2(0.11, 0.07);
    float vvSunSample = 0.0;
    float vvSAmp = 0.55;
    for (int j = 0; j < 3; j++)
    {
        vec2 ip = floor(sp);
        vec2 fp = fract(sp);
        fp = fp * fp * (3.0 - 2.0 * fp);
        float a = fract(sin(dot(ip, vec2(127.1, 311.7))) * 43758.5453);
        float b = fract(sin(dot(ip + vec2(1.0, 0.0), vec2(127.1, 311.7))) * 43758.5453);
        float c = fract(sin(dot(ip + vec2(0.0, 1.0), vec2(127.1, 311.7))) * 43758.5453);
        float d = fract(sin(dot(ip + vec2(1.0, 1.0), vec2(127.1, 311.7))) * 43758.5453);
        vvSunSample += mix(mix(a, b, fp.x), mix(c, d, fp.x), fp.y) * vvSAmp;
        sp = vvRot * sp * 2.05 + vec2(3.7, 1.9);
        vvSAmp *= 0.50;
    }
    float vvLit = clamp(1.0 - smoothstep(0.32, 0.88, vvSunSample) * 0.72 + (1.0 - vvDensity) * 0.30, 0.0, 1.0);
    // Crisp soft silver-lining glow along thin fluffy borders.
    float vvRim = pow(1.0 - vvDensity, 2.0) * smoothstep(0.05, 0.45, vvDensity) * 0.40;

    // Fade smoothly toward horizon so clouds dissolve naturally into distant haze.
    float vvHorizonFade = smoothstep(0.03, 0.24, vvDir.y);
    float vvAlpha = vvDensity * vvHorizonFade * clamp(vvTint.a * 1.15, 0.0, 0.94);

    if (vvAlpha < 0.008) discard;

    // Creamy warm sunlit crest + soft periwinkle-lavender shadowed cloud belly.
    float vvLuma = dot(vvTint.rgb, vec3(0.2126, 0.7152, 0.0722));
    vec3 vvShadowCol = vvTint.rgb * vec3(0.70, 0.74, 0.90);
    vec3 vvSunCol = mix(vvTint.rgb, vec3(1.00, 0.97, 0.93), smoothstep(0.35, 0.85, vvLuma) * 0.55);
    vec3 vvCloudRGB = mix(vvShadowCol, vvSunCol, clamp(vvLit + vvRim, 0.0, 1.0));

    // Gently blend distant clouds into atmospheric haze.
    vvCloudRGB = mix(vec3(0.84, 0.88, 0.96) * max(vvLuma, 0.15), vvCloudRGB, smoothstep(0.04, 0.36, vvDir.y));

    outColor = vec4(vvCloudRGB, vvAlpha);

    #if USE_MOOD_FOG
    outColor.rgb = mix(outColor.rgb, fragFogInfo.rgb, fragFogInfo.a * 0.85);
    #endif
