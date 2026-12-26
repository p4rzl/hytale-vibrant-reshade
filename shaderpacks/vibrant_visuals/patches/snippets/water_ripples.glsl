        // Vibrant Visuals silky multi-octave rolling lake ripples (eliminates blocky tiling).
        vec2 vvWPos = (fragPositionWS.xz + CameraPosition.xz);
        float vvT = Time * 0.65;
        vec2 vvGrad = vec2(0.0);
        {
            vec2 wp1 = vvWPos * 0.48 + vec2(vvT * 0.55, vvT * 0.31);
            vec2 wp2 = vvWPos * 0.97 + vec2(-vvT * 0.42, vvT * 0.63);
            vec2 wp3 = vvWPos * 1.95 + vec2(vvT * 0.78, -vvT * 0.51);
            vec2 wp4 = vvWPos * 3.60 + vec2(-vvT * 0.95, -vvT * 0.68);
            // Analytical trig gradient: silky smooth glassy waves with ultra-low ALU cost.
            vvGrad += vec2(cos(wp1.x + sin(wp1.y * 0.8) * 0.7), cos(wp1.y + sin(wp1.x * 0.9) * 0.6)) * 0.068;
            vvGrad += vec2(cos(wp2.x - sin(wp2.y * 1.1) * 0.5), sin(wp2.y + cos(wp2.x * 0.8) * 0.5)) * 0.042;
            vvGrad += vec2(sin(wp3.x + wp3.y * 0.4), cos(wp3.y - wp3.x * 0.4)) * 0.024;
            vvGrad += vec2(cos(wp4.x - wp4.y * 0.6), sin(wp4.y + wp4.x * 0.5)) * 0.012;
        }
        // Soften high-frequency ripples with distance so far lakes stay razor-mirror smooth!
        float vvWaveDistFade = 1.0 - smoothstep(14.0, 95.0, length(fragPositionWS.xz));
        vec3 vvProcNormal = normalize(vec3(vvGrad.x * (0.45 + 0.55 * vvWaveDistFade), 1.0, vvGrad.y * (0.45 + 0.55 * vvWaveDistFade)));
        vec3 smallWavesNormalOrig = normalize((texelNormal + texelNormal2) - vec3(1.0));
        vec3 bentNormal = normalize(mix(vvProcNormal, normalize(smallWavesNormalOrig * 1.35 + largeWavesNormal * 0.65 + vUpNormal * 9.5 * isHorizontalFaceValue), 0.24));
        // Keep reflections flat on vertical waterfall faces while rippling horizontal lakes.
        bentNormal = normalize(mix(normalize(smallWavesNormalOrig + vUpNormal * 4.0), bentNormal, isHorizontalFaceValue));