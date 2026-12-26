    // Vibrant Visuals airy luminous PostFX finishing pass (runs BEFORE HUD/UI!).
    {
        vec3 vvLin = pow(max(outColor.rgb, vec3(0.0)), vec3(2.2)) * 1.08;
        // Soft Narkowicz ACES filmic roll-off blended at 42% (bright airy daylight, readable caves).
        vec3 vvAces = clamp((vvLin * (2.51 * vvLin + 0.03)) / (vvLin * (2.43 * vvLin + 0.59) + 0.14), 0.0, 1.0);
        vvLin = mix(clamp(vvLin, 0.0, 1.0), vvAces, 0.42);
        vec3 vvCol = pow(max(vvLin, vec3(0.0)), vec3(1.0 / 2.2));

        // Gentle filmic lift keeping skies silky and foliage vibrant without dark crushes.
        float vvMid = 0.48;
        vvCol = clamp((vvCol - vvMid) * 1.03 + vvMid, 0.0, 1.0);
        float vvLum = dot(vvCol, vec3(0.2126, 0.7152, 0.0722));
        vvCol *= mix(1.0, mix(0.97, 1.0, smoothstep(0.0, 0.36, vvLum)), smoothstep(0.02, 0.10, vvLum));

        // Cool periwinkle shadow air + warm sunlit cream highlights.
        vvCol += pow(1.0 - vvLum, 2.0) * smoothstep(0.0, 0.16, vvLum) * 0.075 * vec3(-0.05, 0.02, 0.14);
        vvCol += pow(vvLum, 1.5) * 0.08 * vec3(0.12, 0.06, -0.05);
        vvCol = clamp(vvCol, 0.0, 1.0);

        // Perceptual vibrance (lush emerald leaves, crisp azure sky, natural stone & wood).
        float vvMx = max(vvCol.r, max(vvCol.g, vvCol.b));
        float vvMn = min(vvCol.r, min(vvCol.g, vvCol.b));
        float vvSat = vvMx - vvMn;
        float vvL2 = dot(vvCol, vec3(0.2126, 0.7152, 0.0722));
        vvCol = mix(vec3(vvL2), vvCol, 1.0 + 0.22 * (1.0 - vvSat * 0.85));
        outColor.rgb = clamp(vvCol, 0.0, 1.0);
    }
    outColor.rgb = dither(outColor.rgb);