    albedo = clamp(albedo, vec3(0), vec3(1));

#if !DEFERRED && ALPHA_BLEND
    // Vibrant Visuals seamless 3D volumetric molten lava:
    // - True rotated 3D world-space noise: 100% seamless across every 90-degree
    //   corner, horizontal pool, vertical lavafall, lip, and overhang (zero seams).
    // - Fast sin-free lattice hash (5 rotated 3D octaves total, high FPS).
    // - Smooth C0 glowing fissures + textured dark basalt crust (no flat slabs,
    //   no blurry low-res streaks, no fract() discontinuities).
    if (effectID == EFFECT_LAVA)
    {
        vec3 vvLW = fragPositionWS + CameraPosition;
        vec3 vvP = vvLW + vec3(Time * 0.05, Time * 0.22, -Time * 0.04);

        mat3 vvRot3 = mat3(
            0.80,  0.60, 0.00,
           -0.48,  0.64, 0.60,
            0.36, -0.48, 0.80
        );

        vec3 vvR0 = vvRot3 * vvP;
        vec3 vvR1 = vvRot3 * vvR0;

        // 2 rotated 3D domain-warp octaves (q0, q1, q2)
        float vvQ[3];
        for (int wi = 0; wi < 3; wi++)
        {
            vec3 wp = (wi == 0) ? (vvR0 * 1.0)
                    : (wi == 1) ? (vvR1 * 1.5 + vec3(13.7, 5.3, 9.1))
                                : (vvR1 * 1.5 + vec3(3.1, 17.9, 11.4));
            vec3 ip = floor(wp);
            vec3 fp = fract(wp);
            fp = fp * fp * (3.0 - 2.0 * fp);

            vec3 p0 = fract(ip * vec3(0.1031, 0.1030, 0.0973));
            vec3 p1 = fract((ip + vec3(1.0, 0.0, 0.0)) * vec3(0.1031, 0.1030, 0.0973));
            vec3 p2 = fract((ip + vec3(0.0, 1.0, 0.0)) * vec3(0.1031, 0.1030, 0.0973));
            vec3 p3 = fract((ip + vec3(1.0, 1.0, 0.0)) * vec3(0.1031, 0.1030, 0.0973));
            vec3 p4 = fract((ip + vec3(0.0, 0.0, 1.0)) * vec3(0.1031, 0.1030, 0.0973));
            vec3 p5 = fract((ip + vec3(1.0, 0.0, 1.0)) * vec3(0.1031, 0.1030, 0.0973));
            vec3 p6 = fract((ip + vec3(0.0, 1.0, 1.0)) * vec3(0.1031, 0.1030, 0.0973));
            vec3 p7 = fract((ip + vec3(1.0, 1.0, 1.0)) * vec3(0.1031, 0.1030, 0.0973));

            p0 += dot(p0, p0.yxz + 33.33); float h0 = fract((p0.x + p0.y) * p0.z);
            p1 += dot(p1, p1.yxz + 33.33); float h1 = fract((p1.x + p1.y) * p1.z);
            p2 += dot(p2, p2.yxz + 33.33); float h2 = fract((p2.x + p2.y) * p2.z);
            p3 += dot(p3, p3.yxz + 33.33); float h3 = fract((p3.x + p3.y) * p3.z);
            p4 += dot(p4, p4.yxz + 33.33); float h4 = fract((p4.x + p4.y) * p4.z);
            p5 += dot(p5, p5.yxz + 33.33); float h5 = fract((p5.x + p5.y) * p5.z);
            p6 += dot(p6, p6.yxz + 33.33); float h6 = fract((p6.x + p6.y) * p6.z);
            p7 += dot(p7, p7.yxz + 33.33); float h7 = fract((p7.x + p7.y) * p7.z);

            float nx00 = mix(h0, h1, fp.x);
            float nx10 = mix(h2, h3, fp.x);
            float nx01 = mix(h4, h5, fp.x);
            float nx11 = mix(h6, h7, fp.x);
            vvQ[wi] = mix(mix(nx00, nx10, fp.y), mix(nx01, nx11, fp.y), fp.z);
        }

        vec3 vvWarp = vec3(
            (vvQ[0] - 0.5) * 0.90 + (vvQ[1] - 0.5) * 0.50,
            (vvQ[1] - 0.5) * 0.72 + (vvQ[2] - 0.5) * 0.45,
            (vvQ[2] - 0.5) * 0.90 + (vvQ[0] - 0.5) * 0.50
        );

        vec3 vvA = vvR0 * 1.5 + vvWarp * vec3(1.35, 1.15, 1.35);
        vec3 vvB = (vvRot3 * vvA) * 2.0 + vec3(3.7, -2.1, 6.4);
        vec3 vvC = (vvRot3 * (vvRot3 * vvA)) * 4.0 + vec3(9.2, 4.7, -5.8);

        // 3 rotated multi-scale magma octaves (plates, branching veins, fine grain)
        float vvN[3];
        for (int ni = 0; ni < 3; ni++)
        {
            vec3 mp = (ni == 0) ? vvA : ((ni == 1) ? vvB : vvC);
            vec3 ip = floor(mp);
            vec3 fp = fract(mp);
            fp = fp * fp * (3.0 - 2.0 * fp);

            vec3 p0 = fract(ip * vec3(0.1031, 0.1030, 0.0973));
            vec3 p1 = fract((ip + vec3(1.0, 0.0, 0.0)) * vec3(0.1031, 0.1030, 0.0973));
            vec3 p2 = fract((ip + vec3(0.0, 1.0, 0.0)) * vec3(0.1031, 0.1030, 0.0973));
            vec3 p3 = fract((ip + vec3(1.0, 1.0, 0.0)) * vec3(0.1031, 0.1030, 0.0973));
            vec3 p4 = fract((ip + vec3(0.0, 0.0, 1.0)) * vec3(0.1031, 0.1030, 0.0973));
            vec3 p5 = fract((ip + vec3(1.0, 0.0, 1.0)) * vec3(0.1031, 0.1030, 0.0973));
            vec3 p6 = fract((ip + vec3(0.0, 1.0, 1.0)) * vec3(0.1031, 0.1030, 0.0973));
            vec3 p7 = fract((ip + vec3(1.0, 1.0, 1.0)) * vec3(0.1031, 0.1030, 0.0973));

            p0 += dot(p0, p0.yxz + 33.33); float h0 = fract((p0.x + p0.y) * p0.z);
            p1 += dot(p1, p1.yxz + 33.33); float h1 = fract((p1.x + p1.y) * p1.z);
            p2 += dot(p2, p2.yxz + 33.33); float h2 = fract((p2.x + p2.y) * p2.z);
            p3 += dot(p3, p3.yxz + 33.33); float h3 = fract((p3.x + p3.y) * p3.z);
            p4 += dot(p4, p4.yxz + 33.33); float h4 = fract((p4.x + p4.y) * p4.z);
            p5 += dot(p5, p5.yxz + 33.33); float h5 = fract((p5.x + p5.y) * p5.z);
            p6 += dot(p6, p6.yxz + 33.33); float h6 = fract((p6.x + p6.y) * p6.z);
            p7 += dot(p7, p7.yxz + 33.33); float h7 = fract((p7.x + p7.y) * p7.z);

            float nx00 = mix(h0, h1, fp.x);
            float nx10 = mix(h2, h3, fp.x);
            float nx01 = mix(h4, h5, fp.x);
            float nx11 = mix(h6, h7, fp.x);
            vvN[ni] = mix(mix(nx00, nx10, fp.y), mix(nx01, nx11, fp.y), fp.z);
        }

        float vvR1a = 1.0 - abs(vvN[0] * 2.0 - 1.0);
        float vvR2a = 1.0 - abs(vvN[1] * 2.0 - 1.0);
        float vvR3a = 1.0 - abs(vvN[2] * 2.0 - 1.0);

        float vvV1 = vvR1a * vvR1a; vvV1 *= vvV1;
        float vvV2 = vvR2a * vvR2a; vvV2 *= vvV2;
        float vvV3 = vvR3a * vvR3a * vvR3a;

        float vvVeins = clamp(vvV1 * 0.78 + vvV2 * 0.50 + vvV3 * 0.22, 0.0, 1.0);
        float vvMacro = vvN[0] * 0.48 + vvN[1] * 0.34 + vvN[2] * 0.18;
        float vvTemp = clamp(vvVeins * 0.78 + vvMacro * 0.26 - 0.05, 0.0, 1.0);
        float vvPulse = 0.94 + 0.08 * sin(Time * 1.2 + vvMacro * 4.0);
        vvTemp = clamp(vvTemp * vvPulse, 0.0, 1.0);

        vec3 vvCrust  = vec3(0.13, 0.028, 0.015);
        vec3 vvRed    = vec3(0.50, 0.078, 0.012);
        vec3 vvOrange = vec3(0.95, 0.27,  0.020);
        vec3 vvGold   = vec3(1.00, 0.60,  0.080);
        vec3 vvYellow = vec3(1.00, 0.88,  0.30);
        vec3 vvWhite  = vec3(1.00, 0.98,  0.76);

        vec3 vvMagma = mix(vvCrust, vvRed, smoothstep(0.05, 0.26, vvTemp));
        vvMagma = mix(vvMagma, vvOrange, smoothstep(0.24, 0.50, vvTemp));
        vvMagma = mix(vvMagma, vvGold,   smoothstep(0.48, 0.74, vvTemp));
        vvMagma = mix(vvMagma, vvYellow, smoothstep(0.74, 0.92, vvTemp));
        vvMagma = mix(vvMagma, vvWhite,  smoothstep(0.90, 0.99, vvTemp));

        albedo = clamp(vvMagma, vec3(0.0), vec3(1.0));
        light = max(light, vec3(0.92 + 0.08 * vvTemp));
    }
#endif // !DEFERRED && ALPHA_BLEND
