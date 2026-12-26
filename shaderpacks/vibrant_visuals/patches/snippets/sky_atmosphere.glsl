    // Vibrant Visuals airy atmospheric sky dome (Rayleigh cerulean zenith + silky
    // pale horizon haze + gentle golden Mie glow near sun; keeps night/biomes intact).
    vec4 color = fragBackgroundSunsetColor;
    {
        vec3 vvDir = normalize(fragSpherePosition);
        float vvUp = clamp(vvDir.y, 0.0, 1.0);
        float vvDay = smoothstep(-0.08, 0.25, uSunPosition.y);
        float vvSunset = smoothstep(0.38, 0.02, abs(uSunPosition.y)) * smoothstep(-0.22, -0.02, uSunPosition.y);

        // Preserve non-blue biome moods (e.g. volcanic/corrupted/blood moon) by blending gently.
        float vvBaseLuma = dot(color.rgb, vec3(0.2126, 0.7152, 0.0722));
        float vvBlueBias = clamp((color.b - color.r) * 2.2 + 0.35, 0.0, 1.0);

        vec3 vvZenith = vec3(0.39, 0.58, 0.90);
        vec3 vvMidSky = vec3(0.58, 0.73, 0.95);
        vec3 vvHorizon = vec3(0.84, 0.89, 0.97);

        vec3 vvRayleigh = mix(vvHorizon, vvMidSky, smoothstep(0.0, 0.32, vvUp));
        vvRayleigh = mix(vvRayleigh, vvZenith, smoothstep(0.26, 0.92, vvUp));

        // Gentle warm forward scattering toward sun (especially dreamy at golden hour).
        vec3 vvSunNorm = uSunPosition / max(length(uSunPosition), 0.001);
        float vvSunDot = max(dot(vvDir, vvSunNorm), 0.0);
        float vvMie = pow(vvSunDot, 5.0) * 0.22 + pow(vvSunDot, 42.0) * 0.32;
        vec3 vvMieCol = mix(vec3(1.00, 0.95, 0.86), vec3(1.00, 0.72, 0.45), vvSunset);
        vvRayleigh += vvMieCol * vvMie * (0.65 + 0.55 * vvSunset);

        // Soft rose-peach horizon band during sunrise / sunset.
        float vvBand = pow(1.0 - vvUp, 3.0);
        vvRayleigh = mix(vvRayleigh, vec3(0.98, 0.76, 0.64), vvSunset * vvBand * 0.65);

        float vvMix = vvDay * vvBlueBias * smoothstep(0.04, 0.20, vvBaseLuma) * 0.68;
        color.rgb = mix(color.rgb, vvRayleigh, vvMix);
    }