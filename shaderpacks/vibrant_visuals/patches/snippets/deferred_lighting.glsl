        // Vibrant Visuals airy sunlit directional lighting & soft sky-blue shadows.
        // Keeps sunlit foliage/sand luminous, shadows soft & periwinkle-tinted,
        // and leaves caves, night, and glowing emissives untouched.
        float vvOutdoor = smoothstep(0.14, 0.72, sunOcclusion);
        vec3 vvSunDir = SunPositionWS / max(length(SunPositionWS), 0.001);
        float vvDay = smoothstep(-0.08, 0.22, vvSunDir.y);
        float vvEmissive = hasBloom ? 1.0 : 0.0;
        float vvActive = vvOutdoor * (1.0 - vvEmissive);

        // Gentle shadow curve keeps shadowed forest canopy lush & readable (never muddy).
        float vvShadowCurve = mix(shadow, pow(max(shadow, 0.0), 1.08), vvActive * vvDay);
        vec3 vvShadowBounce = mix(vec3(1.0), vec3(0.80, 0.90, 1.13), vvActive * vvDay * (1.0 - shadow) * 0.72);
        vec3 vvMoonCool = mix(vec3(1.0), vec3(0.85, 0.92, 1.09), vvActive * (1.0 - vvDay) * 0.45);
        vec3 vvSunWarm = mix(vec3(1.0), vec3(1.09, 1.04, 0.93), vvActive * vvDay * smoothstep(0.40, 1.0, shadow) * 0.68);

        vec3 vvFinalLight = light.rgb * vvShadowCurve * vvShadowBounce * vvMoonCool * vvSunWarm;

#if USE_SKY_AMBIENT
        // Soft sunlit canopy top-lift & gentle normal relief for crisp 3D depth.
        float vvNDotSun = clamp(dot(normal, vvSunDir), 0.0, 1.0);
        float vvUp = normal.y * 0.5 + 0.5;
        float vvRelief = mix(1.0, mix(0.94, 1.10, vvNDotSun) * mix(0.95, 1.06, vvUp), vvActive * vvDay * 0.58);
        vvFinalLight *= vvRelief;
#endif
        color.rgb = albedo.rgb * vvFinalLight;