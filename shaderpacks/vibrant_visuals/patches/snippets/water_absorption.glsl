            // Vibrant Visuals physical Beer-Lambert water depth absorption.
            // Crystal-clear turquoise shallows right at the shore (reveals seabed/sand/plants!),
            // deepening smoothly into rich sapphire-teal in deep water.
            float vvDepth = max(deltaZ, 0.0);
            vec3 vvAbsorb = exp(-vvDepth * vec3(0.46, 0.19, 0.10));
            vec3 vvDeepTint = mix(vec3(0.05, 0.22, 0.36), baseWaterColor.rgb * vec3(0.62, 0.85, 1.05), 0.45);
            vec3 vvShallowTint = mix(baseRefractedColor, baseWaterColor.rgb * vec3(0.85, 1.08, 1.08), 0.18);
            float vvFogBlend = 1.0 - exp(-vvDepth * 0.16);
            finalUnderWaterColor.rgb = mix(vvShallowTint * mix(vec3(1.0), vvAbsorb, 0.72), vvDeepTint, clamp(vvFogBlend * 0.88 - 0.04 * IsCameraUnderwater, 0.0, 0.90));