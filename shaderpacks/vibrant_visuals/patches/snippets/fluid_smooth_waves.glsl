                // Vibrant Visuals smooth continuous fluid surface (chunk-safe world coords).
                // Eliminates vanilla's -2*FluidOffsetAmplitude near-camera sink, 4-block waves,
                // and chunk-boundary seams. Lava stays 100% rigid so molten blocks never tear.
                float vvIsLava = (effectID == EFFECT_LAVA) ? 1.0 : 0.0;
                float vvSmoothFade = 1.0 - smoothstep(4.0, maxDistanceForWaves, distToCamera);
                float vvWaveAmp = mix(0.016, 0.0, vvIsLava);
                vec3 vvFluidWP = positionWS.xyz + CameraPosition;
                float vvWave = sin(vvFluidWP.x * 0.28 + Time * 0.90) * cos(vvFluidWP.z * 0.24 - Time * 0.75);
                positionWS.y += vvWave * vvWaveAmp * effectParam * vvSmoothFade;
